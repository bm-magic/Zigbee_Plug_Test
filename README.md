# Zigbee_Plug_Test
# ESP32-C6 Zigbee Sensor and Smart Plug Controller

A working Zigbee coordinator project based on the **ESP32-C6** and the **Arduino-ESP32 Core 4.0.0**.

This project combines Zigbee sensor monitoring, smart plug control, electrical power measurements and radio diagnostics with a graphical touchscreen interface.

## Features

- Zigbee coordinator operation
- Temperature, humidity and battery monitoring
- Zigbee smart plug switching (ON/OFF)
- Electrical measurements:
  - Voltage
  - Current
  - Active power
- Zigbee network pairing controlled by touchscreen
- Radio channel energy scan (channels 11–26)
- Zigbee neighbour information (LQI/RSSI)
- Sensor reception quality monitoring
- ILI9341 display with XPT2046 touchscreen
- SD card support

## Hardware

- ESP32-C6 development board
- ILI9341 TFT display (240 × 320)
- XPT2046 touchscreen controller
- WF-ZTH01 Zigbee temperature and humidity sensor
- Tuya TS011F_plug_3 Zigbee smart plug

## Software

- Arduino IDE
- Arduino-ESP32 Core 4.0.0
- ESP32 Zigbee library
- LovyanGFX display library

## Zigbee Library Modifications

During development, modifications to the Arduino Zigbee library were necessary to:

- Forward incoming ZCL attribute responses and reports to an application callback.
- Access APS reception metadata such as LQI and RSSI.

These modifications are currently implemented locally in the library source files.

A related feature request has been submitted to Espressif:

[Issue #13276 – Expose Zigbee ZCL Response Callbacks and APS LQI/RSSI Metadata](https://github.com/espressif/arduino-esp32/issues/13276)

## Project Status

The project has been tested successfully with an ESP32-C6 coordinator, a Zigbee sensor and a power-monitoring smart plug.

This repository is shared to document the implementation and help other developers working with ESP32 Zigbee applications.

## Note

The project is provided as a development example. Hardware pin assignments and library modifications may need to be adapted for other setups.
