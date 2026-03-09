// Libraries used
#include <DHT.h>
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
 
// Soil Moisture, Water Pump, LDR, DHT11
#define SOIL_ANALOG_PIN 34   // Analog pin for soil sensor
#define SOIL_DIGITAL_PIN 32  // Digital pin for soil sensor
#define PUMP_PIN 26          // Pump control pin (Relay)
#define LDR_PIN 35           // AO from LDR
#define DHT_PIN 19           // DHT11 data pin
#define DHT_TYPE DHT11

int moistureAnalog = 0;
int moistureDigital = 0;

DHT dht(DHT_PIN, DHT_TYPE);  // Initialize DHT sensor

const int moistureThreshold = 3500;  // Lower = wetter, Higher = dryer
inline void pumpOn()  {
  digitalWrite(PUMP_PIN, LOW); 
}
inline void pumpOff() {
  digitalWrite(PUMP_PIN, HIGH);
}

// NPK RS485 7 in 1
#define RS485_RE_DE 4 // RE+DE in GPIO4
#define RS485_RX2 16 // RS485 RO -> RX2
#define RS485_TX2 17 // RS485 DI -> TX2

unsigned char byteRequest[8] = { 0x01,0x03,0x00,0x00,0x00,0x07,0x04,0x08 };
unsigned char byteResponse[19] = {};
const uint32_t REPLY_LEN = 19;
const uint32_t RS485_TIMEOUT = 500; // ms

float moisture, temperature, ph, nitrogen, phosphorus, potassium;
int ec;

unsigned long lastMillis = 0;

inline void rs485_tx() { digitalWrite(RS485_RE_DE, HIGH);}
inline void rs485_rx() { digitalWrite(RS485_RE_DE, LOW);}

uint16_t crc16_modbus(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : (crc >> 1);
    }
  }
  return crc;
}

int16_t u16(uint8_t hi, uint8_t lo) { 
  return ((int16_t)hi << 8) | lo; 
}

bool soilRead(float &moist_pct, float &ph, uint16_t &N, uint16_t &P, uint16_t &K) {
  uint8_t buf[REPLY_LEN] = {0};

  while (Serial2.available()) Serial2.read();
  rs485_tx();
  Serial2.write(byteRequest, sizeof(byteRequest));
  Serial2.flush();
  rs485_rx();

  uint32_t start = millis();
  size_t got = 0;
  while ((millis() - start) < RS485_TIMEOUT) {
    while (Serial2.available()) {
      if (got < REPLY_LEN) buf[got++] = Serial2.read();
    }
    if (got >= REPLY_LEN) break;
  }

  Serial.print("[RS485] got="); Serial.print(got); Serial.print("  data: ");
  for (size_t i=0;i<got;i++){ if(buf[i]<0x10)Serial.print('0'); Serial.print(buf[i],HEX); Serial.print(' ');}
  Serial.println();

  if (got != REPLY_LEN) return false;
  if (buf[0] != 0x01 || buf[1] != 0x03 || buf[2] != 0x0E) return false;

  uint16_t crc_calc = crc16_modbus(buf, REPLY_LEN - 2);
  uint16_t crc_recv = (uint16_t)buf[REPLY_LEN - 2] | ((uint16_t)buf[REPLY_LEN - 1] << 8);
  if (crc_calc != crc_recv) {
    Serial.print("[RS485] CRC mismatch calc=0x"); Serial.print(crc_calc,HEX);
    Serial.print(" recv=0x"); Serial.println(crc_recv,HEX);
    return false;
  }

  // Bytes per datasheet:
  // [3..4]=Moisture x0.1 %, [9..10]=pH x0.1, [11..12]=N, [13..14]=P, [15..16]=K
  moist_pct = u16(buf[3],  buf[4])  * 0.1f;
  ph = u16(buf[9],  buf[10]) * 0.1f;
  N = u16(buf[11], buf[12]);
  P = u16(buf[13], buf[14]);
  K = u16(buf[15], buf[16]);
  return true;
}

// Conection WiFi
const char* ssid = "neus";
const char* password = "neusnigeus";

// Connection MQTT
// const char* mqttHost = "mf06c9ca.ala.dedicated.aws.emqxcloud.com"; // expired
const char* mqttHost = "x5210b15.ala.dedicated.aws.emqxcloud.com";  // new mqtt host
const int mqttPort = 1883;
const char* mqttClient = "esp32-neus";
const char* mqttUser = "neus";
const char* mqttPassword = "neusnigeus";

const char* topicSensorData = "assignment/sensors-data";
const char* topicPumpActuator = "assignment/actuators/water-pump";

WiFiClient espClient;
PubSubClient mqtt(espClient);

void mqttCallback(char* topic, byte* payload, unsigned int len) {   // receive from mqtt broker
  String msg; 
  msg.reserve(len);
  for (unsigned int i=0;i<len;i++) 
    msg += (char)payload[i];
    Serial.println("MQTT IN ");
    Serial.print(topic); 
    Serial.print(";"); 
    Serial.print(msg);
    if (String(topic) == topicPumpActuator) 
      waterPump(msg);
}

void waterPump(String msg) {
  Serial.print("Water Pump initiated: "); 
  Serial.println(msg);
  if (msg.equalsIgnoreCase("ON")) {
    pumpOn();
    delay(2000); // Runs for 2 second every time.
    pumpOff();
  }
}

void ensureMqtt() {
  while (!mqtt.connected()) {
    Serial.print("MQTT Connecting...");
    if (mqtt.connect(mqttClient, mqttUser, mqttPassword)) {
      Serial.println("OK");
      mqtt.subscribe(topicPumpActuator);
    } else {
      Serial.print("fail rc="); 
      Serial.println(mqtt.state());
      delay(500);
    }
  }
}

void setup() {
  Serial.begin(115200);
// Soil Moisture
  pinMode(SOIL_ANALOG_PIN, INPUT);
  pinMode(SOIL_DIGITAL_PIN, INPUT);

// Water pump
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, HIGH); // Pump OFF at start

// DHT 
  dht.begin();

//NPK RS485
  pinMode(RS485_RE_DE, OUTPUT);
  rs485_rx();
  Serial2.begin(4800, SERIAL_8N1, RS485_RX2, RS485_TX2);

// WiFi + MQTT
  // WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("WiFi Connecting");
  while (WiFi.status()!=WL_CONNECTED) {
     delay(400); Serial.print("."); 
  }
  Serial.print("WiFi connected. IP = ");
  Serial.println(WiFi.localIP());

  mqtt.setServer(mqttHost, mqttPort);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(512);
  ensureMqtt();

  delay(2000);
  Serial.println("Data Gathering start");
}

void loop() {
  if (!mqtt.connected()) 
    ensureMqtt();
    mqtt.loop();

  // Read soil sensor
  moistureAnalog = analogRead(SOIL_ANALOG_PIN);
  // moistureDigital = digitalRead(SOIL_DIGITAL_PIN);

  // --- Light Intensity (LDR) ---
  int ldrValue = analogRead(LDR_PIN);
  float lightPercent = map(ldrValue, 0, 4095, 0, 100); 
  // 0 = dark, 100 = bright

  // --- Temperature & Humidity (DHT11) ---
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

 // --- NPK Sensor Command (read 0x03 registers 0x0000 to 0x0006) ---
  moisture = 0.0f;
  ph = 0.0f;
  uint16_t N=0, P=0, K=0;
  bool soilOK = soilRead(moisture, ph, N, P, K);
  if (soilOK) {
    Serial.print("Moist="); Serial.print(moisture,1); Serial.print("%  pH=");
    Serial.print(ph,2); Serial.print("  N="); Serial.print(N);
    Serial.print(" P="); Serial.print(P); Serial.print(" K="); Serial.println(K);
  } else {
    Serial.println("Read failed — using zeros");
  }
  nitrogen = N;
  phosphorus = P;
  potassium = K;

// create JSON
  String payload = "{";
  payload += "\"soil_moisture\":" + String(moistureAnalog) + ",";
  payload += "\"light\":" + String(lightPercent, 1) + ",";
  payload += "\"temperature\":" + String(temperature, 1) + ",";
  payload += "\"humidity\":" + String(humidity, 1)+ ",";
  payload += "\"nitrogen\":" + String(nitrogen, 1)+ ",";
  payload += "\"phosphorus\":" + String(phosphorus, 1)+ ",";
  payload += "\"potassium\":" + String(potassium, 1)+ ",";
  payload += "\"ph\":" + String(ph, 1);
  payload += "}";
  
  if (mqtt.connected()) {
      mqtt.publish(topicSensorData, payload.c_str());
  }

  Serial.println("Published JSON:");
  Serial.println(payload);

  delay(200);  // Small delay for sensor to respond

  // Print readings
  printReadings(moistureAnalog, moistureDigital, lightPercent, temperature, humidity, nitrogen, phosphorus, potassium, ph);

  // Control pump
  if (moistureAnalog > moistureThreshold) {
    Serial.println("Soil is Dry - Pump ON");
    waterPump("ON");
  }

  delay(3000); // Run every 3 seconds
}

// For logging purposes
void printReadings(int moistureAnalog, int moistureDigital, float lightPercent, float temperature, float humidity, int nitrogen, int phosphorus, int potassium, float ph) {
  Serial.println("---- Sensor Readings ----");
  Serial.print("Soil Moisture (Analog): ");
  Serial.print(moistureAnalog);
  Serial.print(" | Digital: ");
  Serial.println(moistureDigital);
  Serial.print("Light Intensity: "); Serial.print(lightPercent); Serial.println("%");
  Serial.print("Temperature: "); Serial.print(temperature); Serial.println(" °C");
  Serial.print("Humidity: "); Serial.print(humidity); Serial.println(" %");
  Serial.print("Nitrogen: "); Serial.println(nitrogen);
  Serial.print("Phosphorus: "); Serial.println(phosphorus); 
  Serial.print("Potassium: "); Serial.println(potassium);
  Serial.print("PH: "); Serial.println(ph);
}


