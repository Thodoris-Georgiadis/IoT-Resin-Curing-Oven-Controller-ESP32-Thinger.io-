IoT Oven Controller for Composite Materials Curing
This repository features an IoT-based thermal control system specifically designed for curing Carbon Fiber and Glass Fiber resins. Built with an ESP32, it automates multi-stage temperature profiles and offers remote monitoring via the Thinger.io platform.  

📋 Project Overview
In composite manufacturing, the curing process is critical for structural integrity. This project replaces manual monitoring with an automated system that follows precise "soak" stages, ensuring the resin reaches its maximum mechanical properties through a controlled heating cycle.  

✨ Key Features
Automated Thermal Profiles: Executes a sequence of temperature stages and durations (e.g., 30°C, 40°C, 60°C).  

Remote Dashboard: Real-time monitoring of current temperature, active stage, and countdown timers via Thinger.io.  

Smart Relay Control: Implements a 1.0°C hysteresis and a minimum "On-Time" of 30 seconds to protect the heating element and relay from rapid switching.  

Safety Logic: Uses reversed relay logic (Active LOW) to ensure the system fails safely in case of signal loss.  

Data Logging: Integration for writing temperature data to a Thinger.io "bucket" for post-flight/post-cure analysis.  

🛠️ Hardware Requirements
Microcontroller: ESP32 (for WiFi connectivity).  

Sensor: DS18B20 OneWire digital thermometer (Pin 2).  

Actuator: High-current Relay for the oven heating element (Pin 3).  

Indicator: Status LED (Pin 4) indicating an active curing cycle.  

⚙️ Software Configuration
The script bestcycle.ino includes a pre-configured 3-stage curing cycle for carbon resin:  

Stage 1: 30°C for 1800 seconds (30 mins).  

Stage 2: 40°C for 1800 seconds (30 mins).  

Stage 3: 60°C for 3600 seconds (60 mins).