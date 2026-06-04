# 🚀 VibeMatrix: Smart AM004 / MC CRYPT LED Matrix Controller

![GitHub release (latest by date)](https://img.shields.io/github/v/release/YOUR_USERNAME/VibeMatrix?style=flat-square)
![License](https://img.shields.io/github/license/YOUR_USERNAME/VibeMatrix?style=flat-square)

![Matrix Demo Placeholder](docs/images/matrix_demo_placeholder.jpg)
*(Add a picture of your LED Matrix displaying something cool here!)*

This project revives a classic, retro **AM004 / AM03127 / MC CRYPT / N00GA / Renkforce / Conrad** RS232 LED matrix (commonly sold as a "Laufschrift", "Message Board", or "Moving Message Display") by replacing its old serial cable with an **ESP8266 or ESP32**. It transforms the "dumb" display into a fully modern, Wi-Fi-enabled Smart Home endpoint with seamless **Home Assistant MQTT Auto-Discovery**.

**Keywords for Search:** `AM004`, `AM03127`, `MC CRYPT`, `N00GA`, `Renkforce`, `Conrad Electronic`, `RS232 LED Matrix`, `Programmable LED Sign`, `Laufschrift`, `Moving Message Display`, `Tri-Color LED Board`, `Smart Home`, `Home Assistant`, `MQTT`, `ESP8266`, `ESP32`, `Wemos D1 Mini`.

> ⚠️ **AI Vibecode Disclaimer:** This project was heavily co-created with the assistance of AI. The codebase was forged through rapid iteration, trial and error, and pure *vibes*. While it works incredibly well for its purpose, the architecture might be a bit unconventional. Contributions and refactors are always welcome!
> 
> ⚠️ **ESP32 Disclaimer:** Please note that while the project includes build configurations and binaries for the ESP32, **it has only been actively tested on an ESP8266 (Wemos D1 Mini) by me**. ESP32 compatibility is provided as-is and may require minor tweaking!

## ✨ Features
* **Home Assistant Plug & Play:** Automatically appears in Home Assistant via MQTT Auto-Discovery. No YAML configuration required!
* **Full AM004 Protocol Support:** Control animations, closing effects, scrolling speeds, colors, and fonts.
* **Multi-Page Memory System:** Save text or data to 26 different memory slots (Pages A-Z) and seamlessly loop them to eliminate screen flickering.
* **Captive Portal Setup:** Built-in Wi-Fi manager. If the ESP loses connection, it hosts its own access point for easy network and MQTT configuration via a web browser.
* **Over-The-Air (OTA) Updates:** Flash new firmware wirelessly.
* **Hardware Diagnostics:** Live Wi-Fi signal strength, IP address, and free memory sensors exposed to Home Assistant.

---

## 🛠️ Hardware Requirements
1. **LED Matrix:** An AM004, MC CRYPT, or N00GA compatible LED matrix.
2. **Microcontroller:** Wemos D1 Mini (ESP8266) or any standard ESP32.
3. **Power Supply:** 5V Power Supply (ensure it provides enough Amps for the matrix, do NOT power the matrix through the ESP!).
4. **Logic Level Shifter (Highly Recommended):** The matrix expects 5V logic, while the ESP outputs 3.3V. *Note from the author: I used a level shifter in my build. I'm not entirely sure if it's strictly necessary for every board, but if you experience dropped characters or blank screens, using a 74HCT125N buffer chip or a standard 3.3V-to-5V level shifter will ensure reliable signal clarity.*

![Wiring Diagram Placeholder](docs/images/wiring_diagram_placeholder.jpg)
*(Add a Fritzing or wiring diagram image here!)*

### Wiring Guide
| Function | ESP8266 (Wemos D1 Mini) | ESP32 | AM004 LED Matrix |
| :--- | :--- | :--- | :--- |
| **Transmit** | **D2** | **GPIO 17** | **RX** (Receive) |
| **Receive** | **D1** | **GPIO 16** | **TX** (Transmit) |
| **Ground** | **GND** | **GND** | **GND** (Common Ground) |

*(Note: The AM004 protocol uses **Inverted RS232 Logic**. This is handled automatically in the software, so do not use a hardware MAX232 inverter!)*

---

## 🚀 Installation & Setup

### Option 1: Quick Install (Pre-compiled Binaries)
If you don't want to compile the code yourself, you can download the ready-to-flash binary files from the [Releases Page](../../releases).
1. Download `firmware_esp8266.bin` or `firmware_esp32.bin`.
2. Flash it to your board using ESP Web Tools or NodeMCU PyFlasher.

### Option 2: Build with PlatformIO
1. Clone this repository to your computer.
2. Open the project in VS Code with the **PlatformIO** extension.
3. Click **Build** and **Upload** to flash the code to your ESP via USB.

### Initial Wi-Fi & MQTT Configuration
1. Power on the ESP and the LED Matrix.
2. On your phone or computer, connect to the new Wi-Fi network called **`VibeMatrix-AP`** (Password: `komisch...`).
3. A Captive Portal will pop up. Enter your home Wi-Fi credentials and your MQTT Broker details (IP, Port, Username, Password).
4. Click Save. The ESP will reboot, connect to your home network, and instantly appear in Home Assistant!

---

## 📖 User Manual & Home Assistant Guide

Once connected to Home Assistant, a new device called **"VibeMatrix"** will appear under your MQTT integration. 

### The "Flicker" Limitation & The Solution
Because this is retro hardware, the matrix processor has no modern "frame buffer". Every time you push a command to update the live screen, the matrix physically pauses its LED multiplexer to read the data, causing a micro-flicker or stutter.

To achieve **100% flicker-free** updates, use the **Target Page** system:

1. Set the **Target Page (Save Slot)** dropdown to `A`.
2. Set your Animation to `Immediate` and Closing Effect to `Hold`.
3. Type your static message (e.g., "Welcome Home!") into the **Display Text** box. It will save to Page A.
4. Change the Target Page to `B`. Send your weather sensor data.
5. In the **Run Page Sequence** text box, type `AB`. 

The Matrix will now smoothly cycle between Page A and Page B on its own forever without any network traffic or screen flickering!

### Special Inline Tags
You can embed special AM004 hardware tags directly into your text messages!
* `<KT>` : Displays the live internal Clock (Time).
* `<KD>` : Displays the live internal Clock (Date).
* `<CC>` / `<CF>` / `<CJ>` : Changes the color of the text (Red, Green, Yellow) mid-sentence!
* `<U41>` : Displays Custom Font Character 41 (Hex).

---

## 📂 Releasing New Versions
If you modify the code and want to release updates, use PlatformIO to compile for both architectures:
* **ESP8266:** Select the `d1_mini` environment.
* **ESP32:** Add an `esp32dev` environment to your `platformio.ini` and build.

Upload the resulting `.bin` files to the GitHub Releases tab!

---

## 🙏 Acknowledgements & Credits
This project was made possible thanks to the foundational research of previous AM004 reverse-engineering efforts:
* **sixleds** - Huge thanks for the initial insight into the raw byte structures of the original Windows drivers! 
* **PubSubClient** - By Nick O'Leary, the gold standard for Arduino MQTT communication.
* **WiFiManager** - By tzapu, for making network provisioning painless.

Developed with ❤️ by Marc & Gemini.

## 📄 License
This project is licensed under the MIT License. See the LICENSE file for details.