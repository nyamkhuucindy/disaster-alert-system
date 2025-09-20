import React from "react";

/*
  boolean icon: 
  shows a colored circle (green or red) with a label next to it
  handy for quick on/off or status indicators
*/

export default function BooleanIcon({ label, value }) {
  return (
    <div className="flex items-center space-x-2 text-sm">
      <span
        className={`w-4 h-4 rounded-full ${
          value==0 ? "bg-green-500" : "bg-red-400"
        }`}
      ></span>
      <span>{label}</span>
    </div>
  );
}
