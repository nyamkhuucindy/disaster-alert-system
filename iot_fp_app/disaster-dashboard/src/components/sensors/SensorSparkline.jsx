import React from "react";
import { LineChart, Line, ResponsiveContainer } from "recharts";

/*
  sensor sparkline:
  tiny line chart (sparkline) for showing recent sensor values
  great for spotting quick trends at a glance
*/


export default function SensorSparkline({ data }) {
  const chartData = data.map((v, i) => ({ value: v, index: i }));
  return (
    <div className="w-full h-16">
      <ResponsiveContainer width="100%" height="100%">
        <LineChart data={chartData}>
          <Line
            type="monotone"
            dataKey="value"
            stroke="#3b82f6"
            strokeWidth={2}
            dot={false}
          />
        </LineChart>
      </ResponsiveContainer>
    </div>
  );
}
