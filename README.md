# Build an ESP32 Based Metal Detector System
metal detection and distance measurement

## 📖 Project Overview

This repository features a complete, open-source guide to building a standalone Pulse Induction (PI) Metal Detector from scratch using an affordable, Wi-Fi-enabled ESP32 microcontroller. Instead of relying on expensive, specialized integrated sensors, this project utilizes a simple hand-wound copper coil and a basic hobbyist-grade switching circuit to scan for targets.
What sets this project apart is its dual-core architecture and wireless telemetry. While one core handles high-speed induction sampling and zero-latency audio feedback, the second core serves a live, mobile-friendly web dashboard. This allows any smartphone connected to the device's Wi-Fi network to track target metrics, depth estimations, and raw signal data in real time. Check out [ESP32 Metal Detector](https://circuitdigest.com/microcontroller-projects/diy-esp32-metal-detector) for detailed tutorial.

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

## ⚙️ How It Works

### 1. Pulse Induction Method
This project uses a Pulse Induction (PI) method for metal detection. The circuit sends a high pulse from the digital pins of the ESP32 to our hand-wound copper coil. After a short period, the pulse is suddenly cut off, creating a magnetic field around the coil. 

When there is no metal near the coil, the magnetic field collapses instantly, causing the voltage to decay rapidly. However, when a metal object is close by, the collapsing magnetic field induces a current—called an **eddy current**—inside the metal target. This eddy current generates its own secondary magnetic field, which opposes the collapse and slows down the overall decay rate, leaving a measurable voltage that stays above our threshold.

### 2. Accessing the Web Dashboard
When the physical hardware is turned ON, you can access the telemetry dashboard with these steps:
1. Connect your smartphone's Wi-Fi to the ESP32 access point using the password defined in the code.
2. Open a web browser (like Google Chrome) and type the IP address displayed in the Arduino Serial Monitor.
3. Hit enter, and the monitoring webpage will load, allowing you to track the metal detector data in real time.

*(Note: For a similar alternative setup, you can also check out our [Arduino Metal Detector](https://circuitdigest.com/microcontroller-projects/diy-arduino-metal-detector-project) project to see how a metal detector can be integrated using an Arduino Nano.)*

## 🔍 Troubleshooting Guide

### 1. Small Objects Are Not Being Detected
* **Fix:** Reduce the `THRESHOLD` value inside your code (for example, lower it from `80` down to `50`). Lowering this value increases the software's sensitivity, allowing it to catch the tiny signal deviations caused by small objects like rings or small coins.

### 2. The Coil Is Not Detecting Any Metal at All
* **Fix:** Scrape the enamel insulation coating off the copper wire ends. Magnet wire features a clear, invisible protective layer that blocks electricity. Use sandpaper or a hobby knife to thoroughly scratch both wire ends down to the bare, shiny copper before soldering them to the circuit.

### 3. The System Is Glitching or Beeping Constantly
* **Fix:** Establish a solid **Common Ground**. Ensure a direct jumper wire links the ESP32 `GND` pin to the Negative (`-`) terminal of your battery charging module. All components must share the same zero-voltage reference to eliminate electrical noise.

### 4. How to Verify If the Coil Is Wound Correctly
* **Fix:** Test continuity and resistance using a digital multimeter:
  * **Continuity:** Set your meter to the continuity mode (the beep setting) and check from end to end to ensure there are no hidden breaks in your winding.
  * **Resistance:** Switch to the lowest Ohm ($\Omega$) setting. A properly wound search coil should register a very low resistance value, typically between **$0.5\ \Omega$ and $2\ \Omega$**.

  ## 🔗 Related Projects

If you enjoyed this project, check out these other ESP32-based tutorials:
* 🎙️ [ESP32 Speech-to-Text Using AI](https://circuitdigest.com/microcontroller-projects/esp32-speech-to-text-using-ai) – Convert spoken audio into digital text using machine learning on the ESP32.
* ⏰ [Speaking Alarm Clock Using Xiao ESP32-S3](https://circuitdigest.com/microcontroller-projects/speaking-alarm-clock-using-xiao-esp32-s3) – Build an audio-assisted smart alarm system with micro-sized development boards.
* ⚡ [IoT-Based Smart Energy Meter with SMS Alert](https://circuitdigest.com/microcontroller-projects/iot-based-smart-energy-meter-with-sms-alert) – Track electrical usage telemetry over the web and receive mobile notifications.
