import React from "react";
import Gauge from "./Gauge";
import BooleanIcon from "./BooleanIcon";

/*
  sensor grid:
  renders different sets of sensor readings depending on the boardId.
  each board has its own mix of gauges and status icons.
*/

export default function SensorGrid({ boardId, sensors }) {
  switch (boardId) {
    case 1: // Flame, Temp, Hum, LPG, CO, Smoke
      return (
        <div className="grid grid-cols-2 md:grid-cols-3 gap-4">
          <BooleanIcon label="Flame" active={sensors.fla} />
          <Gauge label="Temp" value={sensors.t} max={100} />
          <Gauge label="Humidity" value={sensors.hum} max={100} />
          <Gauge label="LPG" value={sensors.lpg} max={5} />
          <Gauge label="CO" value={sensors.co} max={5} />
          <Gauge label="Smoke" value={sensors.sm} max={5} />
        </div>
      );
    case 2: 
      return (
        <div className="grid grid-cols-2 md:grid-cols-3 gap-4">
          <Gauge label="Water Level" value={sensors.wat} max={100} />
          <BooleanIcon label="Rain" active={sensors.r < 1000} />
          <BooleanIcon label="Lightning" active={sensors.li < 50} />
          <BooleanIcon label="Thunder" active={sensors.th > 100} />
          <Gauge label="Temp" value={sensors.t} max={50} />
          <Gauge label="Pressure" value={sensors.p} max={1200} />
          <Gauge label="Humidity" value={sensors.hum} max={100} />
        </div>
      );
    case 3:
      return (
        <div className="grid grid-cols-2 md:grid-cols-3 gap-4">
          <Gauge label="Magnitude" value={sensors.mag} max={10} />
          <Gauge label="EMA Mag" value={sensors.ema} max={10} />
          <Gauge label="Temp" value={sensors.t} max={50} />
          <Gauge label="Humidity" value={sensors.hum} max={100} />
          <Gauge label="Heat Index" value={sensors.hi} max={50} />
          <Gauge label="Pressure" value={sensors.p} max={1200} />
          <Gauge label="Pressure Trend" value={sensors.dp} max={10} />
          <Gauge label="Rain" value={sensors.r} max={1000} />
        </div>
      );
    default:
      return <div>No sensors configured for this board</div>;
  }
}
