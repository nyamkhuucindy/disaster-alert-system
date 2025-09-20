import React from "react";

/*
  side bar:
  vertical navigation menu for switching between pages
  highlights the active page and triggers page changes on click
*/

const Sidebar = ({ setActivePage, activePage }) => {
  // define sidebar menu items
  const menu = [
    { name: "Dashboard", key: "dashboard" },
    { name: "Alert Logs", key: "alerts" },
    { name: "Node Monitoring", key: "nodes" },
    { name: "Custom Alerts", key: "custom" },
  ];

  return (
    <div className="w-64 h-screen bg-gray-800 text-white flex flex-col p-4">
      {/* sidebar title */}
      <h5 className="text-2xl font-bold mb-8">Disaster Alert System</h5>
      {/* render menu buttons */}
      {menu.map((item) => (
        <button
          key={item.key}
          className={`text-left px-4 py-2 rounded mb-2 hover:bg-gray-700 ${
            activePage === item.key ? "bg-gray-700" : ""
          }`}
          onClick={() => setActivePage(item.key)} // set active page when clicked
        >
          {item.name}
        </button>
      ))}
    </div>
  );
};

export default Sidebar;
