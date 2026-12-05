# Smart Soil Analysis Device

**BEEE Project-Based Learning (PBL) — First-Year B.Tech. Bioengineering, MIT World Peace University (MIT-WPU), Pune**

## Overview
The **Smart Soil Analysis Device** is a portable 6-in-1 agricultural soil diagnostic prototype designed to measure critical soil health indicators in real time, helping farmers optimize fertilizer application, reduce input costs, and maximize crop yield.

## Measured & Derived Parameters
* **Directly Measured (6 Parameters):** Nitrogen (N), Phosphorus (P), Potassium (K), Acidity/Alkalinity (pH), Soil Moisture ($\theta$), and Temperature ($^\circ\text{C}$)
* **Calculated Parameter:** Electrical Conductivity (EC) derived mathematically from sensor readings

## Hardware & System Architecture
* **Microcontroller:** ESP32-S3 Super Mini (Xtensa 32-bit dual-core LX7 @ 240 MHz, 3.3V TTL UART)
* **Soil Probe:** SN-3002-TR-THNPKPH-01 (Industrial 6-in-1 IP68 waterproof RS485 Modbus-RTU probe, 4.5V–30V DC)
* **Protocol Bridge:** MAX485 Industrial-Grade Automatic TTL-to-RS485 Converter Board (automatic TX/RX direction control)
* **Power Supply Design:** 12V 1A DC adapter feeding the soil probe directly, stepped down to a regulated 5V rail via an **LM2596 DC-DC Buck Converter** for the ESP32-S3 and MAX485 module with a unified common ground

## Circuit & Wiring Connections
| Source Pin | Destination Pin | Signal / Rail |
| :--- | :--- | :--- |
| **12V Adapter (+)** | Buck `IN+` & Probe Brown (`VCC`) | 12V Power Rail |
| **LM2596 `OUT+` (5V)** | ESP32-S3 `5V` & RS485 `VCC` | Regulated 5V Logic Rail |
| **All Grounds (`-`)** | Adapter `-`, Buck `IN-/OUT-`, Probe Black, ESP32 `GND`, RS485 `GND` | Unified Common Ground |
| **Probe Yellow (`A`)** | RS485 `A+` | RS485 Differential Data (+) |
| **Probe Blue (`B`)** | RS485 `B-` | RS485 Differential Data (-) |
| **RS485 `TXD`** | ESP32-S3 `GPIO 44` (`RX`) | 3.3V TTL UART Receive |
| **RS485 `RXD`** | ESP32-S3 `GPIO 43` (`TX`) | 3.3V TTL UART Transmit |

## Tech Stack & Tools
* **Firmware:** C / C++ (Arduino Framework)
* **Communication Protocols:** RS485, Modbus-RTU, UART Serial
* **Hardware Design:** Dual-rail power regulation, differential bus interfacing, sensor calibration

## Project Team
* **Prathamesh Chandge** — Circuits, Power Supply Design & Hardware Connections
* **Aryan** — Project Overview & Objectives
* **Darsh** — Equipment & Hardware Architecture
* **Yashowardhan** — Agricultural Context & Problem Analysis
