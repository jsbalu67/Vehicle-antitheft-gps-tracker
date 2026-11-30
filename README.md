# Smart Vehicle Anti-Theft & GPS Tracking System

## Overview

An embedded vehicle security and remote ignition control system built using an **Arduino** microcontroller. The prototype detects unauthorized movement or tampering via a 3-axis accelerometer, triggers local audio/visual alerts, acquires live GPS coordinates on demand, and transmits Google Maps location links and status updates to a paired mobile device over Bluetooth.

## Features

- **Tamper & Motion Detection:** Calibrates baseline orientation on startup and monitors 3D acceleration spikes using an **ADXL335** accelerometer.
- **On-Demand GPS Tracking:** Powers up the GPS module upon intrusion detection to acquire latitude/longitude fixes and send clickable Google Maps URLs.
- **Bluetooth Remote Ignition:** Allows authorized users to remotely turn the vehicle relay ON (`1`) or OFF (`0`) via **HC-05/HC-06** serial commands.
- **Local Manual Override:** Supports debounced push-button ignition toggling alongside real-time status reporting on a **16x2 I2C LCD**.

## Hardware Components

- **Arduino (ATmega328P)** – Main microcontroller
- **ADXL335 Accelerometer** – 3-axis analog vibration and tilt sensing
- **GPS Module (NMEA / TinyGPS++)** – Real-time geolocation acquisition
- **HC-05 / HC-06 Bluetooth Module** – Wireless serial telemetry and remote control
- **16x2 I2C LCD (`0x27`)** – Live system and coordinate display
- **5V Relay Module & Buzzer** – Ignition circuit switching and audible intruder alarm

## Authors

Developed as an engineering mini project:

- **Balagopal J** *(Repository Maintainer)*
- **Siya Nadirsha**
- **Ann Mary Sunil**
- **Anay Krishna**
- **Fayiz Muhhamed**
