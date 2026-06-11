import { initializeApp } from "firebase/app";
import { getDatabase, ref, onValue } from "firebase/database";
import { getAuth, signInAnonymously } from "firebase/auth";

const firebaseConfig = {
  apiKey: "AIzaSyByMuj4EQtiURyOgzJ4OvWLOhMEuh4nar0",
  authDomain: "livi-care-web.firebaseapp.com",
  databaseURL: "https://livi-care-web-default-rtdb.firebaseio.com",
  projectId: "livi-care-web",
  storageBucket: "livi-care-web.firebasestorage.app",
  messagingSenderId: "647989531202",
  appId: "1:647989531202:web:05da3da94f827d61c8d3db",
  measurementId: "G-JZWDXFZH85"
};

// Initialize Firebase
const app = initializeApp(firebaseConfig);
const db = getDatabase(app);
const auth = getAuth(app);

// DOM Elements
const connectionDot = document.getElementById('connection-dot');
const connectionText = document.getElementById('connection-text');

const tempVal = document.getElementById('temp-val');
const tempStatus = document.getElementById('temp-status');

const heartVal = document.getElementById('heart-val');
const heartStatus = document.getElementById('heart-status');

const gasVal = document.getElementById('gas-val');
const gasStatus = document.getElementById('gas-status');

const moveVal = document.getElementById('move-val');
const moveStatus = document.getElementById('move-status');

const distVal = document.getElementById('dist-val');
const distStatus = document.getElementById('dist-status');

// Animation helper
const triggerUpdateAnimation = (element) => {
  const parent = element.parentElement;
  parent.classList.remove('value-update');
  void parent.offsetWidth; // trigger reflow
  parent.classList.add('value-update');
};

const updateStatusClass = (element, statusClass) => {
  element.className = 'card-status ' + statusClass;
};

// Authenticate and start listening to Firebase RTDB
connectionText.textContent = "Connecting...";

signInAnonymously(auth)
  .then(() => {
    const animalRef = ref(db, 'Animal');

    onValue(animalRef, (snapshot) => {
      if (snapshot.exists()) {
        const data = snapshot.val();
        
        // Connection UI
        connectionDot.classList.add('connected');
        connectionText.textContent = "Live Updates";

        // --- Temperature ---
        if (data.Temperature !== undefined) {
          tempVal.textContent = parseFloat(data.Temperature).toFixed(1);
          triggerUpdateAnimation(tempVal);
          
          let temp = data.Temperature;
          if(temp < 36) {
            tempStatus.textContent = "Low Body Temperature";
            updateStatusClass(tempStatus, "status-warn");
          } else if(temp <= 39) {
            tempStatus.textContent = "Normal Body Temperature";
            updateStatusClass(tempStatus, "status-good");
          } else {
            tempStatus.textContent = "High Temperature - Fever";
            updateStatusClass(tempStatus, "status-bad");
          }
        }

        // --- Heart Sensor ---
        if (data.HeartSensor !== undefined) {
          heartVal.textContent = data.HeartSensor;
          triggerUpdateAnimation(heartVal);

          if(data.HeartSensor > 1800) {
            heartStatus.textContent = "Heartbeat Detected";
            updateStatusClass(heartStatus, "status-good");
          } else {
            heartStatus.textContent = "Weak / No Heartbeat";
            updateStatusClass(heartStatus, "status-bad");
          }
        }

        // --- Gas Sensor ---
        if (data.GasSensor !== undefined) {
          gasVal.textContent = data.GasSensor;
          triggerUpdateAnimation(gasVal);

          if(data.GasSensor < 1000) {
            gasStatus.textContent = "Air Quality Normal";
            updateStatusClass(gasStatus, "status-good");
          } else if(data.GasSensor < 2500) {
            gasStatus.textContent = "Moderate Gas Detected";
            updateStatusClass(gasStatus, "status-warn");
          } else {
            gasStatus.textContent = "Harmful Gas Detected";
            updateStatusClass(gasStatus, "status-bad");
          }
        }

        // --- Movement ---
        if (data.Movement !== undefined) {
          // Assuming 1 is HIGH (Active) and 0 is LOW
          const isMoving = data.Movement == 1;
          moveVal.textContent = isMoving ? "Active" : "Stationary";
          triggerUpdateAnimation(moveVal);

          if(isMoving) {
            moveStatus.textContent = "Animal is Active";
            updateStatusClass(moveStatus, "status-good");
          } else {
            moveStatus.textContent = "Animal is Not Moving";
            updateStatusClass(moveStatus, "status-warn");
          }
        }

        // --- Distance ---
        if (data.Distance !== undefined) {
          distVal.textContent = parseFloat(data.Distance).toFixed(1);
          triggerUpdateAnimation(distVal);

          if(data.Distance < 30) {
            distStatus.textContent = "Object/Obstacle Nearby";
            updateStatusClass(distStatus, "status-warn");
          } else {
            distStatus.textContent = "No Nearby Obstacle";
            updateStatusClass(distStatus, "status-good");
          }
        }

      } else {
        connectionDot.classList.remove('connected');
        connectionText.textContent = "No Data Found";
      }
    }, (error) => {
      console.error("Firebase error: ", error);
      connectionDot.classList.remove('connected');
      connectionText.textContent = "Connection Error";
    });
  })
  .catch((error) => {
    console.error("Authentication failed: ", error);
    connectionDot.classList.remove('connected');
    connectionText.textContent = "Authentication Error";
  });
