#pragma once
#ifndef SENSOR_H
#define SENSOR_H

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <Adafruit_SHT4x.h>
#include <Adafruit_BME680.h>
#include "01_common.h"
#include "02_hardware.h"

inline Adafruit_SHT4x  sht4Sensor;
inline Adafruit_BME680 bmeSensor;

inline float berechneTaupunkt(float tempC, float humPct) {
  if (humPct <= 0.0f || humPct > 100.0f) return 0.0f;
  const float a = 17.27f;
  const float b = 237.7f;
  float alpha = ((a * tempC) / (b + tempC)) + logf(humPct / 100.0f);
  return (b * alpha) / (a - alpha);
}

inline void initSensor() {
  Wire.begin(SDA_PIN, SCL_PIN, 100000UL);
  Serial.printf("[I2C] Bus gestartet (SDA=%d, SCL=%d)\n", SDA_PIN, SCL_PIN);
}

inline void scanI2CBus() {
  sht40Gefunden    = false;
  bme680Gefunden   = false;
  sht40Ok          = false;
  bme680Ok         = false;
  i2cGeraeteAnzahl = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("I2C gefunden: 0x%02X\n", addr);
      if (addr == ADDR_SHT40)  sht40Gefunden  = true;
      if (addr == ADDR_BME680) bme680Gefunden = true;
      i2cGeraeteAnzahl++;
    }
  }

  if (sht40Gefunden) {
    sht40Ok = sht4Sensor.begin(&Wire);
    Serial.println(sht40Ok ? "[SHT40] Init OK." : "[SHT40] Init fehlgeschlagen.");
  }

  if (bme680Gefunden) {
    bme680Ok = bmeSensor.begin(ADDR_BME680, &Wire);
    if (bme680Ok) {
      bmeSensor.setGasHeater(320, 150);
      Serial.println("[BME680] Init & GasHeater OK.");
    } else {
      Serial.println("[BME680] Init fehlgeschlagen.");
    }
  }

  if (i2cGeraeteAnzahl == 0) {
    Serial.println("[I2C] Keine Geraete gefunden.");
  }
}

inline void readSensorsNow() {
  if (sht40Gefunden && sht40Ok) {
    sensors_event_t humidity, temp;
    if (sht4Sensor.getEvent(&humidity, &temp)) {
      tempInnen = temp.temperature - 0.5f;
      humInnen  = constrain(humidity.relative_humidity, 0.0f, 100.0f);
      taupunktC = berechneTaupunkt(tempInnen, humInnen);
//      Serial.printf("[SHT40]  T=%.2f C | RH=%.1f %% | DP=%.2f C\n", tempInnen, humInnen, taupunktC);
    } else {
      Serial.println("[SHT40]  Lesefehler.");
    }
  }

  if (bme680Gefunden && bme680Ok) {
    if (bmeSensor.performReading()) {
      bmeTempC = bmeSensor.temperature - 3.0f;
      bmeHum   = constrain(bmeSensor.humidity + 9.3f, 0.0f, 100.0f);
      druckHpa = bmeSensor.pressure / 100.0f;
      gasAdc   = static_cast<uint16_t>(min<uint32_t>(bmeSensor.gas_resistance / 1000U, 65535U));
//      Serial.printf("[BME680] T=%.2f C | P=%.1f hPa | Gas=%u kOhm\n", bmeTempC, druckHpa, gasAdc);
    } else {
      Serial.println("[BME680] Lesefehler.");
    }
  }
}

inline void updateSensors() {
  static uint32_t lastRead = 0;
  if (lastRead == 0 || (millis() - lastRead >= SENSOR_INTERVALL_MS)) {
    lastRead = millis();
    readSensorsNow();
  }
}

#endif  // SENSOR_H
