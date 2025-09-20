import { initializeApp } from "firebase/app";
import { getFirestore } from "firebase/firestore";

/*
  firebase setup:
  initializes firebase app and exports firestore database instance
  used for connecting and interacting with cloud firestore
*/

const firebaseConfig = {
  apiKey: "api_key",
  authDomain: "auth_domain",
  projectId: "project_id",
  storageBucket: "storage_bucket",
  messagingSenderId: "messaging_sender_id",
  appId: "app_id",
  measurementId: "measurement_id"
};


// initialize firebase app
const app = initializeApp(firebaseConfig);

// get firestore database instance
export const db = getFirestore(app);