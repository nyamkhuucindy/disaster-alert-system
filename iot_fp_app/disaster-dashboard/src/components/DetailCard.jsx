import React from "react";

/*
  card:
  main container with padding, rounded corners, and a shadow
  used as the wrapper for all card content
*/
function Card({ children, className }) {
 return (
    <div
      className={`border rounded-xl p-6 shadow-lg bg-white w-full min-h-[300px] ${className || ""}`}
    >
      <div className="flex flex-col gap-4">{children}</div>
    </div>
  );
}

/*
  card header:
  optional section at the top of the card, usually holds the title
*/
function CardHeader({ children, className }) {
  return <div className={`mb-3 ${className ?? ""}`}>{children}</div>;
}

/*
  card title:
  styled heading text for the card
*/
function CardTitle({ children, className }) {
  return <h2 className={`text-lg font-semibold ${className ?? ""}`}>{children}</h2>;
}

/*
  card context:
  flexible area for the main body of the card
*/
function CardContent({ children, className }) {
  return <div className={className ?? ""}>{children}</div>;
}

export { Card, CardHeader, CardTitle, CardContent };
