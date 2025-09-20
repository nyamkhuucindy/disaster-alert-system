/*
  sensor schema:
  defines the sensors available on each board
  includes key, label, type, unit (if applicable), and max value for gauges/trends
  type can be 'boolean', 'gauge', or 'trend'
*/

const SENSOR_SCHEMAS = {
  1: [
    { key: "fla", label: "Flame", type: "boolean" },
    { key: "t", label: "Temperature", unit: "°C", type: "gauge", max: 100 },
    { key: "hum", label: "Humidity", unit: "%", type: "gauge", max: 100 },
    { key: "lpg", label: "LPG", type: "gauge", max: 5 },
    { key: "co", label: "CO", type: "gauge", max: 5 },
    { key: "sm", label: "Smoke", type: "gauge", max: 5 }
  ],
  2: [
    { key: "wat", label: "Water Level", type: "gauge", max: 100 },
    { key: "watSt", label: "Water Status", type: "boolean" },
    { key: "r", label: "Rain Level", type: "boolean" },
    { key: "li", label: "Lightning", type: "boolean" },
    { key: "th", label: "Thunder", type: "boolean" },
    { key: "t", label: "Temperature", unit: "°C", type: "gauge", max: 100 },
    { key: "p", label: "Pressure", unit: "hPa", type: "trend", max: 3000 },
    { key: "hum", label: "Humidity", unit: "%", type: "gauge", max: 100 },
  ],
  3: [
    { key: "mag", label: "Magnitude", type: "trend", max: 10 },
    { key: "ema", label: "Magnitude EMA", type: "trend", max: 10 },
    { key: "richter", label: "Richter Scale", type: "trend", max: 10 },
    { key: "t", label: "Temperature", unit: "°C", type: "gauge", max: 100 },
    { key: "hum", label: "Humidity", unit: "%", type: "gauge", max: 100 },
    { key: "hi", label: "Heat Index", unit: "°C", type: "gauge", max: 100 },
    { key: "p", label: "Pressure", unit: "hPa", type: "trend", max: 3000 },
    { key: "dp", label: "Pressure Trend", type: "trend", max: 10  },
    { key: "r", label: "Rain", type: "boolean", max: -4095 }
  ]
};

export default SENSOR_SCHEMAS;
