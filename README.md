# Cloud-Connected TPMS and Fuel Theft Detection System

A real-time IoT-based vehicle monitoring system that monitors tyre pressure, temperature, fuel level, GPS location, and detects possible fuel theft using ESP32 and MQTT.

The system provides a cloud-connected dashboard for remotely monitoring vehicle conditions and viewing real-time data.

## Project Description

This project focuses on developing an IoT-based vehicle monitoring system using ESP32. It monitors tyre pressure and temperature, fuel level, and vehicle location. It also detects possible fuel theft and displays real-time vehicle information through a cloud-connected React dashboard using MQTT communication.

## Features

- Real-time fuel level monitoring using ultrasonic sensor
- Fuel theft detection and refill monitoring
- TPMS using four BMP280 pressure and temperature sensors
- Individual monitoring of all four tyres
- GPS-based vehicle location tracking
- MQTT-based real-time communication
- Cloud-connected vehicle monitoring dashboard
- Live data visualization and alert history

## System Architecture

ESP32 → MQTT Broker → Cloud Dashboard (React.js)

## Technologies Used

- ESP32
- Arduino IDE
- Embedded C/C++
- MQTT Protocol
- HiveMQ MQTT Broker
- React.js
- Node.js
- Express.js
- GitHub

## Hardware Components

- ESP32 Development Board
- 4 × BMP280 Pressure and Temperature Sensors
- TCA9548A I2C Multiplexer
- HC-SR04 Ultrasonic Sensor
- GPS Module

## Software and Tools

- Arduino IDE
- MQTT (broker.hivemq.com)
- React.js
- Node.js
- Express.js
- GitHub

## Working Principle

- ESP32 collects tyre pressure and temperature readings from four BMP280 sensors.
- TCA9548A I2C multiplexer allows communication with all four sensors.
- HC-SR04 ultrasonic sensor measures the fuel level.
- The system monitors fuel-level changes to detect possible theft and refilling.
- GPS module provides vehicle location.
- ESP32 publishes the collected data using MQTT.
- The dashboard receives and displays vehicle information in real time.

## Data Flow

1. Sensors collect vehicle-related data.
2. ESP32 processes the sensor readings.
3. ESP32 publishes data through MQTT.
4. MQTT broker receives and forwards the messages.
5. Cloud dashboard displays the received information.

**MQTT Broker:** `broker.hivemq.com`

## Applications

- Smart vehicle monitoring
- Tyre health monitoring
- Fuel level monitoring
- Fuel theft detection
- Remote vehicle tracking
- IoT-based transportation systems

## Future Enhancements

- Mobile application integration
- Predictive tyre maintenance
- Advanced vehicle health analytics
- Improved security and data encryption
