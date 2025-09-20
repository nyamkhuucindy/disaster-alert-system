###### IoT Disaster Alert System ######

This project uses 4× ESP32-S3-N16R8 boards, each connected to a set of sensors for detecting different natural disasters. The boards communicate via ESP-32 and LoRa to send alerts.


### Board Assignments & Project Structure ###

# Board 1 – Fire & Gas Hazards #
* Purpose: Detects fires, smoke, and harmful gases.
* Sensors:
    - KY-026 Flame Sensor – Detects visible flames.
    - MQ-2 Gas/Smoke Sensor – Detects LPG, CO, smoke.
    - DHT11 – Temperature & humidity, to verify fire-related heat changes.
    - LoRa module
    - Power source (solar panel, battery)

# Board 2 – Water-Based Disasters & Lightning/Thunder #
* Purpose: Detects lightning strikes, thunder, heavy rain, flooding, and tsunami indicators.
* Sensors:
    - YL-83 Rain Sensor – Detects rainfall intensity.
    - Water Level Sensor – Detects flooding.
    - BME280 – Humidity & pressure for storm/flood prediction.
    - KY-018 Photoresistor – Detects lightning flashes.
    - KY-037 Sound Sensor – Detects thunder sounds.
    - LoRa module
    - Power source (solar panel, battery)

# Board 3 – Extreme Weather & Earthquake #
* Purpose: Detects earthquakes, hurricanes, and heatwaves.
* Sensors:
    - BME280 – Pressure drops before storms & hurricanes.
    - YL-83 Rain Sensor – Detects rainfall intensity.
    - ADXL335 Vibration Sensor – Detects strong vibrations from earthquakes or landslides
    - DHT11 – Detects extreme heat for heatwave warnings.
    - LoRa module
    - Power source (solar panel, battery)

# Base Station #
* Purpose: Receives data from all sensor nodes via LoRa, displays alerts and sensor status in real-time, logs events, and triggers alarms or notifications to users.
* Sensors:
    - ESP32 board – Main controller for data reception and processing
    - Buzzer or Speaker – Audible alert for critical warnings
    - LoRa module


### Firmware Project Structure ###

* Board1_FireGas/
    - Firmware for the Fire & Air Hazard node. Handles flame, gas/smoke, and temperature/humidity sensors.

* Board2_Water/
    - Firmware for the Water & Lightning/Thunder node. Handles rain, water level, light (lightning), sound (thunder), and pressure sensors.

* Board3_ExtremeWeatherEarthquake/
    - Firmware for the Extreme Weather & Earthquake node. Handles vibration (earthquake), pressure, temperature, and rain sensors.

* Master_Controller/
    - Firmware for the base station. Collects encrypted LoRa packets from all sensor nodes, decrypts, processes alerts, and triggers warnings or notifications.

* UnitTests/
    - Standalone sketches for verifying individual modules like sensors, LoRa communication, encryption, and calibration before full integration.

* Standalone_INOs/
    - Minimal or demo .ino files without modular separation, useful for quick testing or prototyping.


### Dependencies ###
* Install via Arduino Library Manager:
    - LoRa (by Sandeep Mistry)
    - ArduinoJson
    - DHT sensor library
    - Adafruit BME280
    - Adafruit Unified Sensor
    - Crypto (AES support)
    - Base64


### Instructions To Run Code ###
* Make sure to have all sensors and modules with correct pin mapping to ESP32 boards
* Make sure to have all required dependencies installed for firmware
* To upload INO code to each ESP32 board, it is HIGHLY RECOMMENDED you to use the code from the "Standalone_INOs" folder using the Arduino IDE

