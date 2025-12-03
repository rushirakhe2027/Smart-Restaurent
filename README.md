# Smart Restaurant POS System

**Author:** Rushikesh Y Rakhe (ENTC Engineer, B.Tech)  
**Project Type:** B.Tech Final Year Project

## Overview
The **Smart Restaurant POS System** is an IoT-based solution designed to modernize the restaurant ordering process. It consists of a touchscreen-based ordering unit (Arduino) and a real-time web dashboard (ESP8266) for kitchen and management staff. Customers can browse the menu, place orders, and view their bill directly from the table, while staff receive instant updates on a centralized dashboard.

## Features
- **Touchscreen Ordering:** Interactive 2.4" TFT display for menu browsing and ordering.
- **Real-Time Dashboard:** Web-based dashboard hosted on ESP8266 to view incoming orders, total revenue, and order history.
- **Wireless Communication:** Seamless data transmission between the ordering unit and the dashboard using Serial communication and WiFi.
- **Digital Menu:** Easy-to-update menu with prices.
- **Waiter Calling:** Dedicated button to alert staff.
- **Bill Calculation:** Automatic total calculation and summary display.

## Hardware Requirements
- **Arduino Board** (e.g., Arduino Uno or Mega)
- **ESP8266 NodeMCU** (WiFi Module)
- **2.4" TFT Touchscreen Shield**
- Jumper Wires
- Power Supply (USB/Battery)

## Software Requirements
- **Arduino IDE**
- **Libraries:**
    - `Adafruit_GFX`
    - `MCUFRIEND_kbv`
    - `TouchScreen`
    - `ESP8266WiFi`
    - `ESP8266WebServer`
    - `ArduinoJson`
    - `SoftwareSerial`

## Project Structure
- **`espcode/espcode.ino`**: Code for the ESP8266 NodeMCU. Handles WiFi connection, web server, and dashboard logic.
- **`espcode/arduino code.ino`**: Code for the Arduino. Handles touchscreen interface, menu display, and sending orders to ESP8266.
- **`sketch_feb27a/`**: Contains an alternative/earlier version of the Arduino code with SD card support.
- **`SRPOS_merged.pdf`**: Project documentation/report.

## How It Works
1.  **Ordering:** The customer selects items from the touchscreen menu on the Arduino unit.
2.  **Processing:** The Arduino calculates the total and sends the order details to the ESP8266 via serial communication.
3.  **Display:** The ESP8266 processes the data and updates the web dashboard.
4.  **Monitoring:** Restaurant staff access the dashboard via a web browser (connected to the same WiFi network) to see new orders and track revenue.

## Setup Instructions
1.  **Hardware Connections:**
    - Mount the TFT Shield on the Arduino.
    - Connect Arduino TX (Pin 11) to ESP8266 RX (D5/GPIO14).
    - Connect Arduino RX (Pin 10) to ESP8266 TX (D6/GPIO12).
    - Ensure common ground between Arduino and ESP8266.
2.  **Configuration:**
    - Open `espcode/espcode.ino` and update the `ssid` and `password` variables with your WiFi credentials.
3.  **Upload:**
    - Upload `arduino code.ino` to the Arduino board.
    - Upload `espcode.ino` to the ESP8266 NodeMCU.
4.  **Run:**
    - Power on both devices.
    - Open the Serial Monitor for ESP8266 to find its IP address.
    - Enter the IP address in a web browser to access the dashboard.

## Screenshots
![Project Overview](image.png)
*Project Setup and Interface*

---
*Developed by Rushikesh Y Rakhe*
