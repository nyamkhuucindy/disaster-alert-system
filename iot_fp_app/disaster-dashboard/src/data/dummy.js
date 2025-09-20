// dummy data for testing

import { createContext, useContext } from "react";

export const dummySnapshot = {
  1: {
    id: 1,
    name: "Base Station",
    online: true,
    ip: "192.168.0.101",
    rssi: -65,
    uptime: 82341,
    sensors: {
      bme280: { temperature: 27.4, humidity: 62, pressure: 1012 },
      mq2: { lpg: 180, co: 50, smoke: 120 },
      flame: { detected: false },
      rain: { mm: 0, status: false },
      water_level: { cm: 5, status: "Low" },
      light: { lux: 240 },
      sound: { db: 42 },
    },
    battery: 92,
    solar: 85,
    alerts: [
      { ts: Date.now() - 1000 * 60 * 3, type: "Gas", msg: "High LPG detected", sev: "High" },
      { ts: Date.now() - 1000 * 60 * 20, type: "Rain", msg: "Heavy rain started", sev: "Medium" },
    ],
  },
  2: {
    id: 2,
    name: "Weather Station",
    online: true,
    ip: "192.168.0.102",
    rssi: -72,
    uptime: 125421,
    sensors: {
      bme280: { temperature: 29.1, humidity: 58, pressure: 1009 },
      mq2: { lpg: 50, co: 30, smoke: 40 },
      flame: { detected: false },
      rain: { mm: 5, status: true },
      water_level: { cm: 25, status: "Medium" },
      light: { lux: 180 },
      sound: { db: 50 },
    },
    battery: 80,
    solar: 60,
    alerts: [
      { ts: Date.now() - 1000 * 60 * 5, type: "Water", msg: "Water level rising", sev: "Medium" },
    ],
  },
  3: {
    id: 3,
    name: "Flood Sensor",
    online: false,
    ip: "192.168.0.103",
    rssi: -90,
    uptime: 0,
    sensors: {
      bme280: { temperature: null, humidity: null, pressure: null },
      mq2: { lpg: null, co: null, smoke: null },
      flame: { detected: null },
      rain: { mm: null, status: null },
      water_level: { cm: null, status: null },
      light: { lux: null },
      sound: { db: null },
    },
    battery: null,
    solar: null,
    alerts: [],
  },
};

const DummyContext = createContext();

export const useDummy = () => {
  const ctx = useContext(DummyContext);
  if (!ctx) throw new Error("useDummy must be used within DummyProvider");
  return ctx;
};
