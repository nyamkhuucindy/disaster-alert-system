import React, { createContext, useContext, useState, useEffect } from "react";

/*
  sensor context:
  provides a global store for sensor data fetched from the base board.
  refreshes data every 5 seconds and tracks loading state.
*/

const SensorContext = createContext();

export const SensorProvider = ({ children }) => {
  const [snapshot, setSnapshot] = useState({}); // store latest sensor readings
  const [loading, setLoading] = useState(true); // track if data is being fetched

  const fetchSensorData = async () => {
    try {
      // fetch data from base board
      const res = await fetch("http://192.168.68.105/boards");

      if (!res.ok) {
        throw new Error("Network response not ok");
      }
      const data = await res.json();
      setSnapshot(data); // update snapshot with new data
    } catch (err) {
      console.error("Failed to fetch sensor data", err);
    } finally {
      setLoading(false); // stop loading indicator
    }
  };

  useEffect(() => {
    fetchSensorData(); // initial fetch
    const interval = setInterval(fetchSensorData, 5000); // refresh every 5s
    return () => clearInterval(interval); // cleanup interval on unmount
  }, []);

  return (
    <SensorContext.Provider value={{ snapshot, loading }}>
      {children}
    </SensorContext.Provider>
  );
};

// custom hook to access sensor data
export const useSensor = () => {
  const ctx = useContext(SensorContext);
  if (!ctx) throw new Error("useSensor must be used within SensorProvider");
  return ctx;
};
