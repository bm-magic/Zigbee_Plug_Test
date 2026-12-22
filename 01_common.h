
#pragma once
#ifndef COMMON_H
#define COMMON_H

#include <Arduino.h>

// --- I2C ADRESSEN ---
constexpr uint8_t ADDR_SHT40  = 0x44;
constexpr uint8_t ADDR_BME680 = 0x77;

// --- INTERVALL ---
constexpr uint32_t SENSOR_INTERVALL_MS = 2000;

// --- SHT40 / BME680 ---
inline float tempInnen = 0.0f;
inline float humInnen  = 0.0f;
inline float taupunktC = 0.0f;

inline float bmeTempC  = 0.0f;
inline float bmeHum    = 0.0f;
inline float druckHpa  = 0.0f;
inline uint16_t gasAdc = 0;

inline bool sht40Gefunden  = false;
inline bool bme680Gefunden = false;
inline bool sht40Ok        = false;
inline bool bme680Ok       = false;
inline uint8_t i2cGeraeteAnzahl = 0;

// --- WF_ZTH01 ZIGBEE SENSOR ---
inline float zigTempC = 0.0f;
inline float zigHum   = 0.0f;
inline uint8_t zigBattery = 0;

inline bool zigTempOk    = false;
inline bool zigHumOk     = false;
inline bool zigBatteryOk = false;
inline bool zigSensorOk  = false;

// --- SD-KARTEN STATUS ---
inline bool sdOk          = false;
inline uint32_t sdGroesseMb = 0;
inline char sdTestInfo[36]  = "Nicht getestet";

#endif // COMMON_H

