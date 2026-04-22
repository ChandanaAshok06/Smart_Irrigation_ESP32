# ESP32 Smart Irrigation System with Blynk IoT

This project is an automated, IoT-enabled plant watering system built on the ESP32 microcontroller. It monitors soil moisture, ambient temperature, and humidity, and automatically triggers a water pump when the soil gets too dry. It also features a manual override and real-time monitoring via the Blynk app.

## 🌟 Features
* **Dual Modes**: Switch between Automatic and Manual irrigation via the Blynk App.
* **Safety Cutoff**: The pump automatically shuts off after 15 seconds to prevent overwatering or flooding in case of sensor failure.
* **State Memory**: Saves your Auto/Manual mode preference to the ESP32's flash memory so it remembers your settings after a power outage.
* **Real-time Monitoring**: View Temperature, Humidity, and Soil Moisture directly on your phone or web dashboard.

## 🛠️ Hardware Requirements
* **ESP32** Development Board
* **Analog Soil Moisture Sensor**
* **DHT11** Temperature and Humidity Sensor
* **5V Relay Module** (Active LOW)
* **Mini Water Pump** (DC 3V-5V)
* Jumper wires and power supply

## 🔌 Circuit Connections

### 1. Sensor Wiring
| Component | ESP32 Pin | Notes |
| :--- | :--- | :--- |
| **Soil Moisture Sensor (Data)** | `GPIO 34` | Analog Input. Must use an ADC1 pin (like 34) because ADC2 conflicts with Wi-Fi. |
| **DHT11 (Data)** | `GPIO 14` | Digital Input. |
| **Relay Module (IN / Signal)**| `GPIO 26` | Digital Output. Controls the water pump. |

*Note: Power your sensors by connecting their VCC to the ESP32 3.3V pin and GND to the ESP32 GND pin.*

### 2. Relay & Water Pump Wiring (Important)
Wiring a relay can be confusing. The relay acts as a digital switch to handle the higher current required by the water pump. This project uses an **Active LOW** relay configuration.

**Relay to ESP32:**
* **VCC:** Connect to ESP32 `VIN` (5V)
* **GND:** Connect to ESP32 `GND`
* **IN:** Connect to ESP32 `GPIO 26`

**Relay to Water Pump (The "Switch" Circuit):**
The pump should ideally be powered by an external battery or power supply (e.g., 5V or 12V, depending on your pump), rather than directly drawing heavy current from the ESP32.
1. Connect the **Ground (Negative)** wire of your pump directly to the **Ground (Negative)** of your power supply.
2. Connect the **Positive** wire of your power supply to the **COM (Common)** terminal on the relay module.
3. Connect the **Normally Open (NO)** terminal on the relay to the **Positive** wire of your water pump.

*How it works:* When the ESP32 detects dry soil, it sends a LOW signal to `GPIO 26`. The relay clicks, connecting the COM terminal to the NO terminal, completing the circuit and turning the pump on.

## 📱 Blynk Dashboard Configuration (Virtual Pins)
Set up your Blynk web dashboard or mobile app using the following Datastreams:
* `V0`: Temperature (Value Display)
* `V1`: Humidity (Value Display)
* `V2`: Soil Moisture % (Value Display or Gauge)
* `V3`: Pump Status (LED)
* `V4`: Mode Switch (Switch/Button: 0 = Auto, 1 = Manual)
* `V5`: Manual Pump Control (Button)

## 🚀 Setup Instructions
1. Clone this repository or download the `.ino` file.
2. Open the code in the Arduino IDE.
3. Install the required libraries: `WiFi`, `Blynk`, and `DHT sensor library` by Adafruit.
4. Update the following lines with your own credentials:
   ```cpp
   #define BLYNK_TEMPLATE_ID "Your_Template_ID"
   #define BLYNK_TEMPLATE_NAME "Your_Template_Name"
   #define BLYNK_AUTH_TOKEN "Your_Auth_Token"
   char ssid[] = "Your_WiFi_SSID";
   char pass[] = "Your_WiFi_Password";