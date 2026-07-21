# 🛰️ Real-Time GNSS Spoofing & Cyber-Attack Detector for UAVs

A hardware-software embedded security prototype designed to detect real-time GPS spoofing attacks on Unmanned Aerial Vehicles (UAVs). Built for the **Tech for Impact Hackathon**.

---

## 🎯 Architecture & How It Works

This project utilizes a dual-node ESP32 architecture communicating via low-latency **ESP-NOW**:

1. **Plane Node (`Plane_esp`):**
   * Computes ground-truth position (X, Y) using IMU sensor data (`MPU6050`).
   * Receives incoming GPS telemetry via ESP-NOW.
   * Compares sensor trajectory against GPS coordinates to evaluate signal validity.
   * Streams telemetry data over Serial to Python (`TELEMETRY:...`).

2. **Hacker Node (`Hack_esp`):**
   * Simulates active GPS Cyber Attacks with selectable modes (`0` to `3`).
   * Injects forged GPS telemetry to the Plane Node wirelessly via ESP-NOW.
   * Receives real-time physical ground truth feedback from the plane.

3. **Python Telemetry & Voice AI (`drone_ai.py`):**
   * Parses live telemetry stream from the Plane Node.
   * Displays clean status monitors in the terminal.
   * Triggers asynchronous real-time audio warning alerts upon spoofing detection.

---

## 🛠️ Hardware Requirements
* 2x **ESP32 Development Boards**
* 1x **Adafruit MPU6050 Accelerometer/Gyroscope Sensor**
* Connecting Wires & Breadboards

---

## 🚀 Simulated Cyber Attack Modes
* **Mode 0 (Safe):** Normal operation. GPS coordinates match physical IMU position (Trust = 100%).
* **Mode 1 (Instant Jump / Jamming):** Immediate +100m coordinate shift (Trust = 0%).
* **Mode 2 (Constant Offset):** +30m offset injection (Trust = 0%).
* **Mode 3 (Stealth Ramp Drift):** +0.8m per packet continuous drift (Trust drops as anomaly accumulates).

---

## 📂 Project Structure
```text
GNSS-Spoofing-Detector/
├── Hack_esp/       # Hacker ESP32 Firmware (Spoofing Engine)
├── Plane_esp/      # Plane ESP32 Firmware (Kalman & Anomaly Detector)
├── MACaddress/     # Helper utility to retrieve ESP32 MAC addresses
├── drone_ai.py     # Python Serial Monitor & Voice Alert System
├── .gitignore
└── README.md
