import React from "react";
import { ResponsiveContainer, RadialBarChart, RadialBar, Legend } from "recharts";

/*
  gauge:
  displays a circular progress-style chart with a label and value
  color shifts from green → yellow → red depending on how high the value is
*/

export default function Gauge({ value, label, max = 100 }) {
  const data = [{ name: label, value: Math.min(value, max) }];

  return (
    <div className="w-full h-40 flex flex-col items-center">
      <ResponsiveContainer width="100%" height="100%">
        <RadialBarChart
          cx="50%"
          cy="50%"
          innerRadius="70%"
          outerRadius="100%"
          barSize={15}
          data={data}
        >
          <RadialBar
            minAngle={15}
            background
            clockWise
            dataKey="value"
            cornerRadius={10}
            fill={value > max * 0.75 ? "#ef4444" : value > max * 0.5 ? "#f59e0b" : "#10b981"}
          />
        </RadialBarChart>
      </ResponsiveContainer>
      <span className="mt-2 font-medium">{label}: {value}</span>
    </div>
  );
}
