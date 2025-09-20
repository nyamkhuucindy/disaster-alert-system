import React from "react";
import Card from "../components/Card";
import { useSensor } from "../data/SensorProvider"; 
import SENSOR_SCHEMAS from "../schemas/SensorSchema";
import { saveAlertToCloud } from "../handlers/SaveAlert";

/*
  dashboard:
  main overview page showing node status, average environmental data and recent alerts 
  calculates averages and highlights online/offline nodes
*/

export default function Dashboard() {
  const { snapshot, loading } = useSensor(); // get sensor snapshot and loading state

  if (loading) return <div>Loading sensor data...</div>; // show loading state

  const nodes = Object.entries(snapshot);

  // node stats
  const totalNodes = 4;
  const onlineNodes = nodes.length + 1; // including the base node
  const offlineNodes = totalNodes - onlineNodes;

  // environmental summary (average temp/humidity only from nodes that have them)
  const temperatures = nodes
    .map(([_, n]) => n.sensors?.t)
    .filter(v => v != null);
  const humidities = nodes
    .map(([_, n]) => n.sensors?.hum)
    .filter(v => v != null);

  const avgTemp = temperatures.length
    ? (temperatures.reduce((a, b) => a + b, 0) / temperatures.length).toFixed(1)
    : "--";
  const avgHumidity = humidities.length
    ? (humidities.reduce((a, b) => a + b, 0) / humidities.length).toFixed(0)
    : "--";

  // recent alerts (latest 5)
  const alerts = nodes
    .flatMap(([id, n]) => (n.alerts || []).map(a => ({ ...a, nodeId: id })))
    .sort((a, b) => b.ts - a.ts)
    .slice(0, 5);


  // save to cloud
  alerts.forEach(alert => {
    saveAlertToCloud(alert);
  });

  return (
    <div className="p-6 space-y-6 bg-gray-50 min-h-screen">
      {/* page title */}
      <h1 className="text-2xl font-bold">🌐 Dashboard</h1>

      {/* top overview cards */}
      <div className="grid grid-cols-1 sm:grid-cols-2 md:grid-cols-4 gap-4">
        <Card title="Total Nodes">{totalNodes} nodes</Card>
        <Card title="Online">
          <span className="text-green-600 font-bold">{onlineNodes}</span>
        </Card>
        <Card title="Offline">
          <span className="text-red-600 font-bold">{offlineNodes}</span>
        </Card>
        <Card title="Average Temp / Humidity">
          {avgTemp}°C / {avgHumidity}%
        </Card>
      </div>

      {/* nodes overview */}
      <div className="space-y-4">
        <h2 className="text-xl font-semibold">Node Status</h2>
        <div className="grid grid-cols-1 md:grid-cols-3 gap-4">
          {nodes.map(([id, n]) => {
            const schema = SENSOR_SCHEMAS[n.id] || [];

            return (
              <Card key={id} title={`${n.name}`}>
                <p>
                  Status:{" "}
                  <span
                    className={
                      n.online ? "text-green-600" : "text-red-600"
                    }
                  >
                    {n.online ? "Online" : "Offline"}
                  </span>
                </p>
                <p>RSSI: {n.rssi} dBm</p>
                <p>
                  Uptime: {Math.floor(n.uptime / 3600)}h{" "} {Math.floor((n.uptime % 3600) / 60)}m
                </p>
                <p>
                  SNR: {n.snr} dB
                </p>
              </Card>
            );
          })}
        </div>
      </div>

      {/* recent alerts */}
      <div className="space-y-4">
        <h2 className="text-xl font-semibold">Recent Alerts</h2>
        <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
          {alerts.map((a, idx) => (
            <Card key={idx} title={`${a.type}`}>
              <p>{a.msg}</p>
              <p>
                Severity:{" "}
                <span
                  className={
                    a.sev === "High"
                      ? "text-red-600"
                      : a.sev === "Med"
                      ? "text-yellow-600"
                      : "text-green-600"
                  }
                >
                  {a.sev}
                </span>
              </p>
              <p>Time: {new Date(a.ts).toLocaleTimeString()}</p>
            </Card>
          ))}
        </div>
      </div>
    </div>
  );
}
