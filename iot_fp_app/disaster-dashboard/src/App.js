import React, { useState } from "react";
import Sidebar from "./components/Sidebar";
import Dashboard from "./pages/Dashboard";
import AlertLogs from "./pages/AlertLogs";
import NodeMonitoring from "./pages/NodeMonitoring";
import CustomAlerts from "./pages/CustomAlerts";

/*
  app:
  main entry point of the application
  manages which page is active and renders the sidebar and page content
*/

function App() {
  const [activePage, setActivePage] = useState("dashboard"); // track which page is active

  // choose which page component to render
  const renderPage = () => {
    switch (activePage) {
      case "dashboard":
        return <Dashboard />;
      case "alerts":
        return <AlertLogs />;
      case "nodes":
        return <NodeMonitoring />;
      case "custom":
        return <CustomAlerts />;
      default:
        return <Dashboard />;
    }
  };

  return (
    <div className="flex h-screen">
      {/* sidebar navigation */}
      <Sidebar setActivePage={setActivePage} activePage={activePage} />

      {/* main page content */}
      <div className="flex-1 flex flex-col">
        <div className="flex-1 overflow-auto bg-gray-100">{renderPage()}</div>
      </div>
    </div>
  );
}

export default App;
