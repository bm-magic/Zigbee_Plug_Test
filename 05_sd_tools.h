#pragma once
#ifndef STATS_H
#define STATS_H

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <string.h>
#include "01_common.h"
#include "02_hardware.h"

inline float tagesWirkungsgradSumme = 0.0f;
inline int luefterMinutenHeute      = 0;
inline float wirkungsgradGestern     = 0.0f;
inline int luefterStundenGestern    = 0;

inline void setStatsChipSelectInactive() {
#ifdef TFT_CS
  digitalWrite(TFT_CS, HIGH);
#endif
#ifdef T_CS
  digitalWrite(T_CS, HIGH);
#endif
#ifdef SD_CS
  digitalWrite(SD_CS, HIGH);
#endif
}

inline void configureStatsChipSelectPins() {
#ifdef TFT_CS
  pinMode(TFT_CS, OUTPUT);
#endif
#ifdef T_CS
  pinMode(T_CS, OUTPUT);
#endif
#ifdef SD_CS
  pinMode(SD_CS, OUTPUT);
#endif
  setStatsChipSelectInactive();
}

inline bool initStatsSD() {
  sdOk = false;
  sdGroesseMb = 0;
  snprintf(sdTestInfo, sizeof(sdTestInfo), "Init...");

  configureStatsChipSelectPins();
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, -1);
  setStatsChipSelectInactive();

  if (!SD.begin(SD_CS, SPI, 1000000UL)) {
    setStatsChipSelectInactive();
    Serial.println("[SD] SD.begin() fehlgeschlagen.");
    snprintf(sdTestInfo, sizeof(sdTestInfo), "SD Fehler");
    return false;
  }

  sdcard_type_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    setStatsChipSelectInactive();
    Serial.println("[SD] Keine SD-Karte erkannt (CARD_NONE).");
    snprintf(sdTestInfo, sizeof(sdTestInfo), "Keine Karte");
    return false;
  }

  sdGroesseMb = static_cast<uint32_t>(SD.cardSize() / (1024ULL * 1024ULL));
  sdOk = true;
  setStatsChipSelectInactive();

  Serial.printf("[SD] OK | Groesse: %lu MB\n", static_cast<unsigned long>(sdGroesseMb));
  snprintf(sdTestInfo, sizeof(sdTestInfo), "OK (%lu MB)", static_cast<unsigned long>(sdGroesseMb));
  return true;
}

inline bool testStatsSDReadWrite() {
  if (!sdOk) {
    Serial.println("[SD-RW] Abbruch: SD nicht initialisiert.");
    return false;
  }

  const char *testPfad = "/sd_test.txt";
  const char *schreibText = "ESP32-C6 SD Test OK\n";

  setStatsChipSelectInactive();

  File fWrite = SD.open(testPfad, FILE_WRITE);
  if (!fWrite) {
    setStatsChipSelectInactive();
    Serial.println("[SD-RW] Fehler beim Oeffnen zum Schreiben.");
    snprintf(sdTestInfo, sizeof(sdTestInfo), "Schreibfehler");
    return false;
  }

  size_t written = fWrite.print(schreibText);
  fWrite.close();
  setStatsChipSelectInactive();

  if (written == 0) {
    Serial.println("[SD-RW] Keine Bytes geschrieben.");
    snprintf(sdTestInfo, sizeof(sdTestInfo), "0 Bytes geschr.");
    return false;
  }

  File fRead = SD.open(testPfad, FILE_READ);
  if (!fRead) {
    setStatsChipSelectInactive();
    Serial.println("[SD-RW] Fehler beim Oeffnen zum Lesen.");
    snprintf(sdTestInfo, sizeof(sdTestInfo), "Lesefehler");
    return false;
  }

  char lesePuffer[64] = {0};
  size_t len = fRead.readBytesUntil('\n', lesePuffer, sizeof(lesePuffer) - 1);
  fRead.close();
  setStatsChipSelectInactive();

  lesePuffer[len] = '\0';
  bool match = (strncmp(lesePuffer, "ESP32-C6 SD Test OK", 19) == 0);

  Serial.printf("[SD-RW] Geschrieben: %u B | Gelesen: '%s' | Match: %s\n",
                static_cast<unsigned int>(written),
                lesePuffer,
                match ? "JA" : "NEIN");

  if (match) {
    snprintf(sdTestInfo, sizeof(sdTestInfo), "RW OK (%lu MB)", static_cast<unsigned long>(sdGroesseMb));
  } else {
    snprintf(sdTestInfo, sizeof(sdTestInfo), "Daten-Mismatch");
  }

  return match;
}

#endif // SD_TOOLS_H
