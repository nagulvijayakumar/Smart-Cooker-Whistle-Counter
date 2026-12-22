# Smart Cooker Whistle Counter 🍳

## Project Overview
The Smart Cooker Whistle Counter is an automated hardware project designed to detect and count pressure cooker whistles. Once the preset whistle count is reached, a servo motor automatically turns the cooker knob to the OFF position.

This project aims to improve convenience and reduce the need for continuous manual monitoring.

## Key Features
- Automatic whistle detection.
- Vibration and sound sensor combination.
- Real-time whistle counting.
- Adjustable target whistle count.
- Automatic stove knob control using a servo motor.
- Arduino Uno and ESP32 communication.

## Hardware Components
- Arduino Uno
- ESP32
- SW-420 Vibration Sensor
- HW-484 Sound Sensor
- SG90 Servo Motor
- Logic Level Shifter
- Connecting wires and power supply

## Working Principle
1. The vibration and sound sensors monitor cooker activity.
2. When both sensors detect a whistle, the system registers it.
3. The Arduino counts the detected whistles.
4. The ESP32 communicates with the Arduino and can provide control commands.
5. When the target count is reached, the servo motor turns the cooker knob to the OFF position.

## Repository Structure
- `Smart_Cooker_Whistle_Counter.ino` – Arduino source code.
- `images/` – Project photographs.
- `circuit/` – Circuit diagram.
- `documentation/` – Project report and documentation.

## Achievement
**Winner – 24-Hours Hardware Hackathon, FUSION 2026**

- Theme 9: Smart Home and Consumer Electronics
- Organized by: Department of First Year Engineering, KPR Institute of Engineering and Technology
- Event dates: 4–5 December 2026

## Team Members
- Nagul
- Danuwanth
- Nixo Pavithan
- Aadhavan
- Siva Mahkil

## Developed At
KPR Institute of Engineering and Technology  
Department of VLSI

**Project Category:** Smart Home Automation / Embedded Systems
