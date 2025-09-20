import React, { useEffect, useState } from "react";
import { collection, query, orderBy, getDocs } from "firebase/firestore";
import { db } from "../config/FirebaseConfig";

/*
  alert logs:
  fetches and displays recent sensor alerts from firestore
  refreshes data every 10 seconds and shows a simple table
*/

export default function AlertLogs() {
  const [alerts, setAlerts] = useState([]); // store fetched alerts
  const [loading, setLoading] = useState(true); // track loading state

  useEffect(() => {
    async function fetchAlerts() {
      try {
        // query the 'alert-logs' collection, order by timestamp descending
        const q = query(collection(db, "alert-logs"), orderBy("ts", "desc"));
        const querySnapshot = await getDocs(q);
        const fetchedAlerts = querySnapshot.docs.map(doc => doc.data());
        setAlerts(fetchedAlerts);
      } catch (err) {
        console.error("Error fetching alerts:", err); // log any errors
      } finally {
        setLoading(false); // stop loading indicator
      }
    }

    fetchAlerts(); // initial fetch

    const interval = setInterval(fetchAlerts, 10000); // refresh every 10s
    return () => clearInterval(interval);  // cleanup interval on unmount
  }, []);

  if (loading) return <p className="p-6">Loading alerts...</p>; // show loading state

  return (
    <div className="p-6">
      {/* table title */}
      <h1 className="text-2xl font-bold mb-6">📋 Alert Logs</h1>

      {/* alerts table */}
      <table className="w-full table-auto border-collapse border border-gray-300">
        <thead>
          <tr className="bg-gray-100">
            <th className="border px-2 py-1">Type</th>
            <th className="border px-2 py-1">Message</th>
            <th className="border px-2 py-1">Severity</th>
            <th className="border px-2 py-1">Value</th>
            <th className="border px-2 py-1">Time</th>
          </tr>
        </thead>
        <tbody>
          {alerts.length === 0 ? (
            // show if no alerts are present
            <tr>
              <td className="border px-2 py-1 text-center" colSpan={4}>No alerts</td>
            </tr>
          ) : (
            // render each alert
            alerts.map((a, i) => (
              <tr key={i}>
                <td className="border px-2 py-1">{a.type}</td>
                <td className="border px-2 py-1">{a.msg}</td>
                <td className="border px-2 py-1">{a.sev}</td>
                <td className="border px-2 py-1">{a.val}</td>
                <td className="border px-2 py-1">{a.ts}</td>
              </tr>
            ))
          )}
        </tbody>
      </table>
    </div>
  );
}
