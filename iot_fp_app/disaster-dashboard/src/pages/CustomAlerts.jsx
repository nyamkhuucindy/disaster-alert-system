import React, { useState } from "react";
import Card from "../components/Card";
import { useSensor } from "../data/SensorProvider"; 

/*
  custom alerts :
  allows users to set custom alert thresholds for each board
  each board has a card with sensor selection, severity, and value input
  updates are sent to the base board via POST request
*/

// options for each board
const boardSensors = {
  1: [
    { value: "temp", label: "Temperature" },
    { value: "humidity", label: "Humidity" },
  ],
  2: [
    { value: "water", label: "Water Level" },
    { value: "temp", label: "Temperature" },
  ],
  3: [
    { value: "humidity", label: "Humidity" },
    { value: "rain", label: "Rain" },
  ],
};

export default function CustomAlerts() {
  const { updateThreshold } = useSensor(); // get sensor update function

  // track form state for each board
  const [board1, setBoard1] = useState({ sensor: "temp", value: "", sev: "Low" });
  const [board2, setBoard2] = useState({ sensor: "temp", value: "", sev: "Low" });
  const [board3, setBoard3] = useState({ sensor: "humidity", value: "", sev: "Low" });

  // helper to render each board's card
  const renderCard = (title, card, setCard, boardId, options) => (
    <Card title={title}>
      <div className="flex gap-2 items-center">
        {/* dropdown to select sensor */}
        <select
          className="border rounded p-2"
          value={card.sensor}
          onChange={(e) => setCard({ ...card, sensor: e.target.value })}
        >
          {options.map((opt) => (
            <option key={opt.value} value={opt.value}>
              {opt.label}
            </option>
          ))}
        </select>

        {/* dropdown to select severity */}
        <select
        className="border rounded p-2"
        value={card.sev}
        onChange={(e) => setCard({ ...card, sev: e.target.value })}
        >
            <option value="Low">Low</option>
            <option value="Med">Med</option>
            <option value="High">High</option>
        </select>

        {/* input for threshold value */}
        <input
          type="number"
          className="border rounded p-2 w-32"
          placeholder="Enter value"
          value={card.value}
          onChange={(e) => setCard({ ...card, value: e.target.value })}
        />

        {/* button to submit update */}
        <button
          onClick={() => handleUpdate(boardId, card, setCard)}
          className="bg-blue-500 text-white px-4 py-2 rounded"
        >
          Update
        </button>
      </div>
    </Card>
  );

  // handle sending threshold update to base board
  const handleUpdate = async (boardId, card, setCard) => {
    if (!card.value) return alert("Please enter a value!");

    try {
        const res = await fetch("http://192.168.68.105/config", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
            id: boardId,
            sensor: card.sensor,
            val: parseFloat(card.value),
            sev: card.sev
        }),
        });

        if (!res.ok) throw new Error("Failed to update threshold");

        alert(`Board ${boardId} → ${card.sensor} threshold updated to ${card.value}`);
        setCard({ ...card, value: "" }); // reset input value
    } catch (err) {
        console.error(err);
        alert("Error sending update to base board");
    }
  };

  return (
    <div className="p-6 grid gap-6">
      {/* page title */}
      <h1 className="text-2xl font-bold mb-6">🚨 Custom Alerts</h1>

      {/* render cards for each board */}
      {renderCard("Board 1 Alerts", board1, setBoard1, 1, boardSensors[1])}
      {renderCard("Board 2 Alerts", board2, setBoard2, 2, boardSensors[2])}
      {renderCard("Board 3 Alerts", board3, setBoard3, 3, boardSensors[3])}

      {/* notes section */}
      <div className="mt-8 p-4 border rounded bg-gray-50">
        <h2 className="text-lg font-semibold mb-2">📌 Notes</h2>
        <ul className="list-disc ml-6 space-y-1 text-gray-700">
          <li>
            <strong>Board 1:</strong> LPG, CO, and Smoke thresholds follow{" "}
            <em>standard PPM scale</em> and should not be modified.
          </li>
          <li>
            <strong>Board 3:</strong> Magnitude, Heat, Temperature, and
            Pressure thresholds follow{" "}
            <em>Richter scale</em> and <em>Heat Index scale</em> and should be
            adjusted accordingly.
          </li>
        </ul>
      </div>
    </div>
  );
}
