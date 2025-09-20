import React from "react";

/*
  sensor bar:
  simple progress bar that shows a sensor reading against its max value
  includes a label, current value, and optional unit
*/

export default function SensorBar({ label, value, max, unit }) {
  const percentage = Math.min((value / max) * 100, 100);

  return (
    <div>
      <div className="flex justify-between text-sm">
        <span>{label}</span>
        <span>
          {value} {unit || ""}
        </span>
      </div>
      <div className="w-full h-3 bg-gray-200 rounded-full">
        <div
          className="h-3 rounded-full bg-blue-500 transition-all"
          style={{ width: `${percentage}%` }}
        ></div>
      </div>
    </div>
  );
}
