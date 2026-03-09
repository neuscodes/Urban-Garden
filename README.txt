Smart Urban Garden Assignment

Arduino IDE
- Extract the code (UrbanGardenV2.ino)
- Change the connection details to your own credentials. It has been labelled with 'Connection WiFi' and 'Connection MQTT'
- Make sure you have the hardware component set up like the Schematic Diagram.
- Connect to a port, upload the code into ESP32.
- Launch your hotspot/WiFi
- Look at the serial monitor to confirm your connection. Make sure the baud rate is 115200.

Node-RED
- Extract Node RED Flow.json
- Run node-red on your device. Type node-red in command prompt
- In the canvas, click the top right corner > import > select a file to import
- Locate and select Node RED Flow.json
- Press Import
- NOTE: Change the information for MQTT broker and InfluxDB credentials to your own.

Grafana
- Extract Grafana.json
- Launch and Login to your Grafana.
- Click Dashboard > New > Import > Upload dashboard JSON file
- Drop or select the JSON file from your device
- Change the name and UID if there is a matching one.
- Press Import

InfluxDB
- Run influx.exe
- Open command prompt, locate your influxDB location. (Example: "C:\influxdb-1.x.x")
- Create a database inside the influxDB.
- Once inside, import the json file to create the measurement. (sensor_data.json)
- Check your database for the measurement.

Credentials
MQTT Broker: mf06c9ca.ala.dedicated.aws.emqxcloud.com (expires Sept 4 2025)
MQTT Broker (New): x5210b15.ala.dedicated.aws.emqxcloud.com (expires Sept 22 2025)