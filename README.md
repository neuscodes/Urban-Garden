# Smart Urban Garden Assignment

This project demonstrates a **Smart Urban Garden IoT system** using an ESP32 microcontroller with data visualization through Node-RED, InfluxDB, and Grafana.

---

# Project Components

The system consists of the following components:

* **Arduino IDE** – Firmware for the ESP32 device
* **Node-RED** – Data flow processing
* **InfluxDB** – Time-series database storage
* **Grafana** – Data visualization dashboard

---

# Arduino IDE Setup

### 1. Extract the firmware

Locate and extract the file:

```
UrbanGardenV2.ino
```

### 2. Update connection credentials

Modify the following sections inside the code:

* `Connection WiFi`
* `Connection MQTT`

Replace the values with **your own credentials**.

### 3. Hardware setup

Ensure the hardware components are connected according to the **Schematic Diagram** provided.

### 4. Upload firmware to ESP32

1. Connect your ESP32 to your computer.
2. Select the correct **COM port** in Arduino IDE.
3. Upload the code to the device.

### 5. Enable network

Turn on your **WiFi or mobile hotspot**.

### 6. Verify connection

Open the **Serial Monitor** and set the baud rate to:

```
115200
```

Check the output to confirm successful connection.

---

# Node-RED Setup

### 1. Extract Node-RED Flow

Extract the file:

```
Node RED Flow.json
```

### 2. Start Node-RED

Open **Command Prompt** and run:

```
node-red
```

### 3. Import the flow

1. Open the Node-RED web interface.
2. Click **Menu (top right corner)**.
3. Select **Import**.
4. Choose **Select a file to import**.
5. Locate and select:

```
Node RED Flow.json
```

6. Click **Import**.

### Important

Update the following credentials with your own:

* **MQTT Broker**
* **InfluxDB Credentials**

---

# Grafana Setup

### 1. Extract dashboard file

```
Grafana.json
```

### 2. Import dashboard

1. Launch and log in to **Grafana**.
2. Navigate to:

```
Dashboard → New → Import
```

3. Upload the **Grafana.json** file.
4. Change the **Dashboard Name** and **UID** if duplicates exist.
5. Click **Import**.

---

# InfluxDB Setup

### 1. Start InfluxDB

Run:

```
influx.exe
```

### 2. Navigate to the InfluxDB directory

Example:

```
C:\influxdb-1.x.x
```

### 3. Create a database

Create a new database inside InfluxDB.

### 4. Import measurement schema

Import the JSON file:

```
sensor_data.json
```

This will create the required **measurement structure**.

### 5. Verify

Check your database to confirm the measurement was created successfully.

---

# Credentials

### MQTT Broker

```
mf06c9ca.ala.dedicated.aws.emqxcloud.com
```

Expiration date:

```
September 4, 2025
```

### MQTT Broker (New)

```
x5210b15.ala.dedicated.aws.emqxcloud.com
```

Expiration date:

```
September 22, 2025
```

---

# Notes

* Ensure all credentials are updated before running the system.
* Hardware must match the **schematic diagram** for proper functionality.
* Make sure the **ESP32 baud rate is set to 115200** in the serial monitor.

---

## Disclaimer
This project was developed as part of an assignment.

The software and hardware implementations are provided as-is without any guarantees for real-world deployment. The system was tested within the scope of the academic project, and is not evaluated for production or commercial use.

Any usage of the code or design from this repository is done at the **user's own risk.**

---

## Author/Credits

Cho Jing Shun Alvin\
Fresh Graduate\
Asia Pacific University of Technology & Innovation (APU)\
Bachelor of Science (Honours) in Information Technology\
Major: Internet of Things (IoT)

---