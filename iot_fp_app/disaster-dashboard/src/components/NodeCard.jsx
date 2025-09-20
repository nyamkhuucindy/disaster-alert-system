import React from "react";
import BooleanIcon from "./sensors/BooleanIcon";
import SensorBar from "./sensors/SensorBar";
import SensorSparkline from "./sensors/SensorSparkline";
import SENSOR_SCHEMAS from "../schemas/SensorSchema";

export default function NodeCard({ node }) {
  if (!node) return null; // return nothing if node is not provided

  const schema = SENSOR_SCHEMAS[node.id] || []; // get the sensor schema for this node

  return (
    <div className="border rounded-lg p-6 shadow-md bg-white w-full md:w-[500px]">
      <h2 className="text-lg font-semibold mb-4">
        Node {node.id} - {node.name} - {node.online ? "🟢 Online" : "🔴 Offline"} 
      </h2>

      {/* connectivity & power info */}
      <div className="mb-4 grid grid-cols-2 gap-4 text-sm">
        <div>📶 RSSI: {node.rssi ?? "--"} dBm</div>
        <div>⏱ Uptime: {Math.floor(node.uptime / 3600)}h{" "} {Math.floor((node.uptime % 3600) / 60)}m</div>
        <div>🔋 Battery: {node.battery ?? "--"}%</div>
      </div>

      {/* render sensors based on schema */}
      <div className="mb-4 grid grid-cols-1 sm:grid-cols-2 gap-4">
        {schema.map((s) => {
          const val = node.sensors[s.key];
          if (val === undefined) return null; // skip if sensor value is missing

          if (s.type === "boolean") {
            return (
              <BooleanIcon key={s.key} label={s.label} value={!!val} />
            );
          } else {
            return (
              <div key={s.key} className="space-y-1">
                <SensorBar
                  label={s.label}
                  value={val}
                  max={s.max} // max value for the sensor bar
                  unit={s.unit} // optional unit display
                />
              </div>
            );
          }
        })}
      </div>

      {/* recent alerts section */}
      {node.alerts?.length > 0 && (
        <div className="mt-4">
          <h3 className="font-semibold mb-1">Recent Alerts:</h3>
          <ul className="space-y-1 text-sm">
            {node.alerts.slice(-3).reverse().map((alert, idx) => (
              <li
                key={idx}
                className={`${
                  alert.sev === "High"
                    ? "text-red-600"
                    : alert.sev === "Medium"
                    ? "text-orange-500"
                    : "text-green-600"
                }`}
              >
                [{new Date(alert.ts).toLocaleTimeString()}] {alert.type}:{" "}
                {alert.msg} ({alert.sev})
              </li>
            ))}
          </ul>
        </div>
      )}
    </div>
  );
}
