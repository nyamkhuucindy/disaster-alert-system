###### Disaster Alert System Web App ######

A real-time monitoring dashboard for environmental and disaster sensors. This web application provides live node monitoring, custom alerts, historical alert logs, and a dashboard overview for easier decision-making in disaster-prone areas.


### Features ###
- Live Dashboard: View total nodes, online/offline status, and average environmental readings (temperature, humidity).
- Node Monitoring: Monitor individual sensor nodes with detailed info on temperature, humidity, - pressure, gas levels, and other connected sensors.
- Alert Logs: See a live feed of recent alerts collected from all sensor nodes, including severity, type, and timestamp.
- Custom Alerts: Configure thresholds for sensors to generate alerts according to your needs.
- Real-Time Updates: Sensor data is fetched from base boards every few seconds for near real-time monitoring.


### Tech Stack ### 
- Frontend: React, Tailwind CSS, Recharts
- Backend: Base boards exposing sensor data over HTTP
- Database: Firebase Firestore (for storing alerts)
- Communication: HTTP requests to sensor nodes


### Folder Structure ###
src/
├─ components/      # reusable UI components like Card, Navbar, Sidebar, NodeCard
├─ pages/           # main pages: Dashboard, NodeMonitoring, AlertLogs, CustomAlerts
├─ data/            # SensorProvider context for live sensor data
├─ schemas/         # SENSOR_SCHEMAS defining sensors per board
├─ handlers/        # helper functions (e.g., SaveAlert)
├─ config/          # Firebase configuration
└─ App.jsx          # main app entry point


### Installation ###
* Install dependencies:
    - npm install

* Configure Firebase:
    - Update src/config/FirebaseConfig.js with your Firebase project settings.

* Start the development server:
    - npm start

* Open the app in browser at http://localhost:3000.

* Usage:
    - Dashboard: View overall node status and environmental stats.
    - Node Monitoring: Inspect each node’s live sensor readings.
    - Alert Logs: Review all alerts stored in Firestore.
    - Custom Alerts: Set thresholds for sensors to trigger alerts.



### Notes ###
* Sensor data is fetched from the base board’s IP on a particular WIFI connection (currently http://192.168.68.105/boards). Update the URL in SensorProvider.js if needed.

* Custom alerts update the base board via HTTP POST requests to http://192.168.68.105/config.
