import React from "react";

/*
  card:
  simple container with a border, shadow, and optional title
  wraps content to keep layout consistent and clean
*/

export default function Card({ title, children, className }) {
  return (
    <div
      className={`border rounded-lg p-4 shadow-md bg-white ${className ? className : ""}`}
    >
      {title && <h2 className="text-lg font-semibold mb-2">{title}</h2>}
      {children}
    </div>
  );
}
