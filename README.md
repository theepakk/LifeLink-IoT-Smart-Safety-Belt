# LifeLink – IoT-Enabled Smart Safety Belt for Elderly Health Monitoring

An IoT-based wearable safety system designed to monitor elderly people, detect potential falls, track their location and provide emergency assistance.

## 1. Project Overview

LifeLink is an IoT-enabled smart safety belt developed to improve the safety and well-being of elderly individuals. The system uses an ESP32 microcontroller integrated with multiple sensors and communication modules to monitor physical movement, body temperature and geographical location.

When a potential fall is detected, the system can provide an alert through its emergency communication mechanism. Sensor information and device status are transmitted to Firebase for remote monitoring.

## 2. Objectives

- Monitor elderly people's physical movements.
- Detect potential fall incidents using an accelerometer and gyroscope.
- Monitor temperature using the DS18B20 sensor.
- Track geographical location using GPS.
- Provide emergency notification using GSM.
- Provide medication reminders using a buzzer.
- Store and monitor sensor information through Firebase.

## 3. Hardware Components

| Component | Purpose |
|---|---|
| ESP32 | Main microcontroller |
| MPU6050 | Accelerometer and gyroscope |
| DS18B20 | Temperature monitoring |
| NEO-6M GPS | Location tracking |
| SIM800L GSM | Emergency communication |
| Buzzer | Alert and reminder indication |
| Li-ion Battery | Power supply |
| Power bank module | Battery power management |

## 4. Software and Technologies

- Arduino IDE
- Embedded C/C++
- ESP32
- Firebase Realtime Database
- GPS communication
- GSM communication
- IoT technology

## 5. System Architecture

The ESP32 acts as the central controller and interfaces with the MPU6050, DS18B20, NEO-6M GPS, SIM800L GSM and buzzer.

The collected sensor information is processed by the ESP32 and transmitted to Firebase for remote monitoring.

## 6. Circuit Diagram

![LifeLink Circuit Diagram](LifeLink_CircuitDiagram.jpg)

The circuit integrates the sensors, communication modules, buzzer and battery supply with the ESP32 microcontroller.

## 7. Pin Configuration

| Module | ESP32 GPIO |
|---|---|
| MPU6050 SDA | GPIO 21 |
| MPU6050 SCL | GPIO 22 |
| DS18B20 Data | GPIO 4 |
| Buzzer | GPIO 27 |
| SIM800L UART | GPIO 16, GPIO 17 |
| NEO-6M GPS UART | GPIO 26, GPIO 25 |

Verify the UART connections against the final hardware wiring before reproducing the circuit.

## 8. Working Principle

1. The MPU6050 continuously measures acceleration and angular movement.
2. The ESP32 processes the movement data to identify potential fall events.
3. The DS18B20 measures temperature.
4. The GPS module provides geographical coordinates when a valid GPS fix is available.
5. The GSM module supports emergency communication.
6. The buzzer provides audible alerts and reminders.
7. The ESP32 sends sensor information and device status to Firebase.

## 9. Firebase Monitoring

Firebase Realtime Database is used to store and monitor device-level information.

The project output includes:

- Acceleration values (ax, ay, az)
- Total acceleration magnitude
- Pitch and roll angles
- Temperature readings
- Latitude and longitude
- Speed
- Fall detection status
- Timestamp

### Firebase Output Screenshots

**Device 001**

![LifeLink Device 001](lifelink001_output.png)

**Device 002**

![LifeLink Device 002](lifelink002_output.png)

**Device 003**

![LifeLink Device 003](lifelink003_output.png)

**Device 004**

![LifeLink Device 004](lifelink004_output.png)

Note: These screenshots contain recorded test outputs. Invalid sensor readings, such as -127°C or zero GPS coordinates, should be treated as sensor or GPS-fix errors rather than valid measurements.

## 10. Source Code

The Arduino source code is available in this repository:

[LifeLink_Code.ino](LifeLink_Code.ino)

## 11. Applications

- Elderly healthcare monitoring
- Fall incident monitoring
- Emergency assistance systems
- Remote patient monitoring
- IoT-based wearable safety devices

## 12. Future Enhancements

- Mobile application for caregivers.
- Improved fall detection accuracy.
- Continuous health monitoring.
- Medication scheduling and notifications.
- Improved battery efficiency.
- Cloud-based alert history and analytics.

## 13. Project Information

**Project Title:** LifeLink – An IoT-Enabled Smart Safety Belt for Elderly Health Monitoring and Emergency Assistance

**Team Members:** Theepak K

**Department:** Electronics and Communication Engineering

**Institution:** K.S. Rangasamy College of Technology

---

Developed as an IoT and Embedded Systems project.
