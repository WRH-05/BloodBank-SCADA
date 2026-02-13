# Smart Blood Bank Monitoring System (IoT/SCADA)

## Project Overview
This project was developed as a final assignment for the **"Industrial Supervision"** college course. It serves as a comprehensive attempt to implement a modern **SCADA IoT system**, transitioning from traditional industrial communication standards (like RS485) to a flexible **MQTT over WiFi** architecture.

The system is designed to monitor and manage blood bank environmental conditions and inventory in real-time, ensuring that life-saving resources are stored within strict parameters and tracked for expiry.

## Key Features
- **True SCADA Implementation:** Unlike previous iterations (see [Comparison](#comparison-with-previous-work) below), this version utilizes a dedicated MQTT broker and a Node-RED supervisory layer, mirroring industrial SCADA architectures.
- **Real-time Environmental Monitoring:** Continuous tracking of Temperature and Humidity using a DHT22 sensor.
- **Dynamic Inventory Management:** 
  - Tracks total, fresh, and expired blood bags.
  - Automated shelf-life algorithm (simulated as 10 seconds = 10 days).
  - Manual local controls via physical buttons (Add/Remove).
- **Remote Supervisory Control:**
  - Remote activation of the cooling system (simulated via LED).
  - Remote inventory adjustments via the Node-RED dashboard.
- **Multi-Level Alarms:** 
  - Local buzzer triggers when temperature thresholds (0°C - 6°C) are breached.
  - Visual alerts on the SCADA dashboard.
- **Visual Feedback:** Real-time data display on a 16x2 I2C LCD.

## Architecture & Technologies
The project follows a 3-tier IoT architecture:

1.  **Field Layer (Hardware):**
    - **ESP32:** The "Edge" controller handling sensor fusion and logic.
    - **DHT22:** High-precision temperature and humidity sensor.
    - **I2C LCD:** 16x2 display for local status updates.
    - **Actuators:** Buzzer for local alarms and LED for cooling control.
2.  **Communication Layer:**
    - **MQTT Protocol:** Lightweight messaging protocol using the `test.mosquitto.org` broker.
    - **WiFi:** ESP32 connects to local networks to bridge field data to the cloud.
3.  **Supervisory Layer (SCADA/HMI):**
    - **Node-RED:** An industrial-grade flow-based development tool used to build the monitoring logic and the operator dashboard.

## Comparison with Previous Work
This project is an evolution of a [prior repository](https://github.com/WRH-05/DISHACK) created a year ago.
- **Old Project:** Used **ThingSpeak**, which is primarily a data logging service. It lacked the real-time two-way control and local supervisory logic required for industrial standards.
- **Current Project:** Implements a **True SCADA IoT System**. By using MQTT and Node-RED, it provides millisecond-latency communication, custom logic flows, and a professional-grade dashboard, making it a viable prototype for industrial supervision.

## Screenshots & Diagrams
### Circuit Design
<img src="images/circuit.png" alt="Circuit Diagram" width="600">

### Node-RED Flow Architecture
<img src="images/nodes.png" alt="Node-RED Flow Diagram" width="600">

### SCADA Dashboard
<img src="images/dashboard.png" alt="SCADA Dashboard" width="600">

## How to Run
1.  **Simulation:** The project is fully simulated in [Wokwi](https://wokwi.com/projects/451511324533779457). Simply open the link and start the simulation.
2.  **Backend:** 
    - Install Node-RED on your machine.
    - Import the JSON flow from [backend/flows.json](backend/flows.json).
    - Ensure your MQTT nodes are connected to `test.mosquitto.org`.
3.  **Firmware:** If deploying to real hardware, use the code in [firmware/esp32-dht22.ino](firmware/esp32-dht22.ino).

---
*Developed for the Industrial Supervision Class.*
