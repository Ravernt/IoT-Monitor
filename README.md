
# IoT Monitor

## Overview

IoT Monitor is a command-line application written in C that monitors multiple simulated IoT devices using MQTT.

It connects to a Mosquitto broker, receives and processes JSON telemetry messages using cJSON, maintains device information, detects abnormal sensor values, and publishes MQTT alerts.

In addition, the application generates a device summary every 10 seconds and checks whether devices are active. A device is considered active if it has sent a message within the last 20 seconds.

## Features

- Asynchronous MQTT communication using libmosquitto.
- JSON parsing and validation using cJSON.
- Monitoring multiple IoT devices.
- Temperature, humidity, and battery monitoring.
- Configurable alert thresholds.
- Automatic warning detection and MQTT alert publishing.
- Periodic device summaries and inactivity detection.
- Optional output logging.
- Configuration file and command-line argument support.
- Automatic reconnection and graceful shutdown.

## Project Structure

```text
IoT-Monitor/
├── Unity/               # Unity testing framework
├── config/              # Configuration file
├── simulator/           # Python MQTT simulator
├── src/                 # C source and header files
├── tests/               # Unit tests
├── screenshots/         # Test screenshots
├── Makefile
├── README.md
└── .gitignore
```

## Requirements

- Linux
- GCC and GNU Make
- Mosquitto MQTT broker and clients
- libmosquitto-dev
- libcjson-dev
- Python 3 (for the simulator)
- paho-mqtt (for the simulator)

Install commands (for Ubuntu):

```bash
sudo apt update
sudo apt install -y gcc make libc6-dev mosquitto mosquitto-clients libmosquitto-dev libcjson-dev python3 python3-pip python3-venv
```

## Installation and Building

Clone the repository:

```bash
git clone https://github.com/Ravernt/IoT-Monitor.git
cd IoT-Monitor
```

Build the application:

```bash
make
```

Clean generated files:

```bash
make clean
```

Find executable in: `builds/iot_monitor`


## Configuration

The application loads settings from `config/iot_monitor.conf`.

Example:

```ini
# MQTT broker
host=localhost
port=1883

# Output
output_file=monitor.log

# Alert thresholds
high_temperature_threshold=30
high_humidity_threshold=80
low_battery_threshold=20
```

### Command-Line Arguments

| Argument | Description | Default Value |
|---|---|---|
| `-H HOST` | MQTT broker hostname | localhost |
| `-P PORT` | MQTT broker port | 1883 |
| `-o FILE` | Optional output log file | - |
| `-h` | Display help | - |

Command-line arguments override the corresponding settings loaded from the configuration file.

Example:

```bash
./builds/iot_monitor -H localhost -P 1883 -o monitor.log
```

## MQTT Communication

The system consists of three components:

1. Python simulator generates telemetry.
2. Mosquitto broker receives and forwards messages.
3. C application processes telemetry and publishes alerts.

### Topics

| Purpose | Topic |
|---|---|
| Device telemetry | `iot/devices/<device_id>/telemetry` |
| Device alerts | `iot/devices/<device_id>/alert` |

The application subscribes to all device telemetry topics using:

```text
iot/devices/+/telemetry
```

### Telemetry Format

```json
{
    "device_id": "sensor_01",
    "temperature": 24.5,
    "humidity": 56.2,
    "battery": 85,
    "timestamp": 1794301200
}
```

Incoming messages are validated before updating device information. All fields must be present and have valid data types. Humidity and battery must be between 0 and 100. Temperature must be between -50 and 100.

### Alert Format

```json
{
    "device_id": "sensor_01",
    "alert": "LOW_BATTERY",
    "value": 15,
    "timestamp": 1794301200
}
```

Alerts are published to the corresponding device's alert topic.

## Device Monitoring and Alerts

The application maintains the latest information for each device:

- Device ID
- Temperature
- Humidity
- Battery level
- Last received timestamp

A device summary is displayed every 10 seconds, including its activity status and time since the last update.

### Alert Thresholds

| Condition | Alert |
|---|---|
| Temperature > 30 °C | `HIGH_TEMPERATURE` |
| Humidity > 80% | `HIGH_HUMIDITY` |
| Battery < 20% | `LOW_BATTERY` |

When a threshold is reached, the application displays a warning and publishes an MQTT alert.
Thresholds can be changed in the `config/iot_monitor.conf` file.

## Running

Start the Mosquitto broker:

```bash
sudo systemctl enable --now mosquitto
```

Start the C application:

```bash
./builds/iot_monitor
```

Create virtual environment in another terminal:

```bash
cd simulator
python3 -m venv .venv
source .venv/bin/activate
pip install "paho-mqtt>=2.0"
```

Start the Python simulator:
```bash
python3 mqtt-simulator.py
```

Application should start receiving sensor messages

## Testing

Tests were performed using WSL2 Ubuntu, Mosquitto and Python simulator. MQTT messages were also published manually using Mosquitto command-line tools.

### Unit Tests

The project uses the Unity testing framework to test JSON parsing and telemetry validation.

Unit tests can be run with:

```bash
make tests
```

The 14 declared test cases cover:

- Valid, empty, incomplete, and malformed JSON.
- Invalid data types and empty device IDs.
- Invalid temperature values.
- Negative and out-of-range humidity and battery values.
- Negative timestamps.

### Integration Test Scenarios

The following scenarios demonstrate the application's main functionality and error handling.

**1. Connecting to a running Mosquitto broker**

```bash
./builds/iot_monitor
```

Result:
   
![MQTT broker connection](screenshots/connection.PNG)

**2. Receiving telemetry from multiple devices**

Publish telemetry from two devices:

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_01/telemetry \
-m "{\"device_id\":\"sensor_01\", \
\"temperature\":15.5, \
\"humidity\":50, \
\"battery\":85, \
\"timestamp\":$(date +%s)}"
```

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_02/telemetry \
-m "{\"device_id\":\"sensor_02\", \
\"temperature\":20.5, \
\"humidity\":32, \
\"battery\":65, \
\"timestamp\":$(date +%s)}"
```

Result:
   
![Multiple device monitoring](screenshots/multiple-devices.PNG)

**3. Detecting abnormal sensor values**

High temperature:

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_01/telemetry \
-m "{\"device_id\":\"sensor_01\", \
\"temperature\":40, \
\"humidity\":32, \
\"battery\":65, \
\"timestamp\":$(date +%s)}"
```

High humidity:

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_01/telemetry \
-m "{\"device_id\":\"sensor_01\", \
\"temperature\":20.5, \
\"humidity\":85, \
\"battery\":65, \
\"timestamp\":$(date +%s)}"
```

Low battery:

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_01/telemetry \
-m "{\"device_id\":\"sensor_01\", \
\"temperature\":20.5, \
\"humidity\":50, \
\"battery\":5, \
\"timestamp\":$(date +%s)}"
```

Result:
   
![Alert detection](screenshots/warnings.PNG)

**4. Publishing MQTT alert messages**

Subscribe to alert topics in a separate terminal:

```bash
mosquitto_sub -h localhost -t 'iot/devices/+/alert' -v
```

Publish telemetry that triggers an alert:

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_01/telemetry \
-m "{\"device_id\":\"sensor_01\", \
\"temperature\":35, \
\"humidity\":50, \
\"battery\":85, \
\"timestamp\":$(date +%s)}"
```

Result:
   
![MQTT alert publishing](screenshots/published-alert.PNG)

**5. Handling malformed JSON messages**

Publish an empty JSON object:

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_01/telemetry -m '{}'
```

Publish telemetry containing an invalid data type:

```bash
mosquitto_pub -h localhost -t iot/devices/sensor_01/telemetry \
-m "{\"device_id\":\"sensor_01\", \
\"temperature\":\"aaa\", \
\"humidity\":50, \
\"battery\":85, \
\"timestamp\":$(date +%s)}"
```

Result:
Invalid or incomplete messages are ignored without crashing the application.

**6. Handling broker disconnection and reconnection**

Restart the broker while the C application is running:

```bash
sudo systemctl restart mosquitto
```

The application should attempt to reconnect and resume telemetry reception.

Result:
   
![MQTT broker reconnection](screenshots/reconnect.PNG)

**7. Graceful shutdown using Ctrl+C**

Press `Ctrl+C` while the application is running.

The application should stop its MQTT loop, disconnect from the broker, close open files, and release allocated resources.

Result:

![Graceful application shutdown](screenshots/shutdown.PNG)

## Limitations and Possible Improvements

- Persistent device information.
- MQTT QoS 1 support.
- MQTT authentication and TLS encryption.
- More comprehensive automated integration tests.
- Configurable device inactivity timout and valid sensor value ranges.
