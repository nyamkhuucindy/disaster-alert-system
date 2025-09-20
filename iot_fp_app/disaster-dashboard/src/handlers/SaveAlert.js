import { collection, addDoc } from "firebase/firestore";
import { db } from "../config/FirebaseConfig";

/*
  saveAlertToCloud:
  saves a sensor alert object to the firestore "alert-logs" collection.
  logs success or failure to the console.
*/

export async function saveAlertToCloud(alert) {
  try {
    // add a new document to the "alert-logs" collection
    await addDoc(collection(db, "alert-logs"), {
      nodeId: alert.nodeId,
      type: alert.type,
      msg: alert.msg,
      sev: alert.sev,
      val: alert.val,
      ts: alert.ts
    });
    console.log("Alert saved to Firestore:", alert); // log success
  } catch (error) {
    console.error("Error saving alert:", error); // log any errors
  }
}
