import SENSOR_SCHEMAS from "../schemas/SensorSchema";
import NodeCard from "../components/NodeCard";
import { useSensor } from "../data/SensorProvider"; // live sensor data

/*
  node monitoring:
  displays all connected sensor nodes using NodeCard components
  shows a message if no nodes are connected
*/

export default function NodeMonitoring() {
  const { snapshot, loading } = useSensor(); // get live sensor snapshot

  if (loading) return <div>Loading sensor data...</div>; // show loading state

  const safeSnapshot = snapshot || {};  // fallback to empty object if snapshot is undefined

  return (
    <div className="p-6">
      {/* page title */}
      <h1 className="text-2xl font-bold mb-4">⚡ Node Monitoring</h1>

      {/* grid of node cards */}
      <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6">
        {Object.values(safeSnapshot).map((node) => {
          const schema = SENSOR_SCHEMAS[node.id] || []; // get sensor schema for this node
          return (
            <NodeCard
              node={node}
              schema={schema}
            />
          );
        })}

        {/* show message if no nodes are connected */}
        {Object.values(safeSnapshot).length === 0 && (
          <div className="col-span-full text-center text-gray-500 italic">
            No nodes connected yet...
          </div>
        )}
      </div>
    </div>
  );
}