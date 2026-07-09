# Metal_detector
metal detection and distance measurement 

## 📖 Project Overview

This repository features a complete, open-source guide to building a standalone Pulse Induction (PI) Metal Detector from scratch using an affordable, Wi-Fi-enabled ESP32 microcontroller. Instead of relying on expensive, specialized integrated sensors, this project utilizes a simple hand-wound copper coil and a basic hobbyist-grade switching circuit to scan for targets.
What sets this project apart is its dual-core architecture and wireless telemetry. While one core handles high-speed induction sampling and zero-latency audio feedback, the second core serves a live, mobile-friendly web dashboard. This allows any smartphone connected to the device's Wi-Fi network to track target metrics, depth estimations, and raw signal data in real time.

## ⚙️ Core Architecture & Features

* **Pulse Induction (PI) Engine:** Employs high-frequency magnetic pulse sampling that easily ignores wet sand, ground mineralization, and mud.
* **Dual-Core Execution:** Core 0 runs high-speed signal sampling and non-blocking buzzer routines, while Core 1 manages the asynchronous wireless network traffic to prevent interface lag.
* **Wireless Mobile Dashboard:** Web-based interface displaying real-time signal deviation (Diff), calculated depth estimations, and live threshold configurations.
* **Acoustic Telemetry:** Drives a passive piezo buzzer using dynamic, proximity-aware clicking intervals that accelerate as a target approaches the coil.

## 🛠️ Components needed

| SI.NO | COMPONENTS | FUNCTION |
| :--- | :--- | :--- |
| 1. | Microcontroller | Processes data and hosts Wi-Fi. |
| 2. | Resistor ($200\Omega$, $220\Omega$) | Protects pins and damps signals. |
| 3. | Capacitor ($0.1\text{ nF}$ (Ceramic)) | Smooths power and reduces noise. |
| 4. | Diode (1N4007) | Blocks high voltage spikes. |
| 5. | Copper Wire | Wounds into the sensing coil. |
| 6. | buzzer | Clicks faster near metal targets. |
| 7. | LED | Flashes visually with audio clicks. |
| 8. | Battery | Provides power to the circuit |
| 9. | Battery Charging module | Recharges battery safely and efficiently. |


