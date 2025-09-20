###### IoT Disaster Alert System ######


### Overview

    This project is an IoT disaster monitoring system using ESP32-S3 boards to detect fires, gas leaks, floods, earthquakes, and extreme weather. The boards communicate via LoRa and ESP-NOW, sending encrypted alerts to a base station, which displays them on a web dashboard.


### Folder Structure
* iot_fp_ino/ – Contains all ESP32 INO code and modular C++/header SRC files for the boards:
    - Board 1: Fire & Gas
    - Board 2: Water & Lightning
    - Board 3: Extreme Weather & Earthquake
    - Base Station
* iot_fp_app/ – Contains the web app for real-time alert visualization and node status.


### Features
    - Hazard detection: Fire, gas, smoke, flood, earthquake, lightning, extreme heat.
    - Encrypted communication: AES + Base64 over LoRa.
    - Local alerts: Buzzer and red LED for immediate hazard notifications.
    - Web dashboard: Live alerts, historical logs, node battery and status.