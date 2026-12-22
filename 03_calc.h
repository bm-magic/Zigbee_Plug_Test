#pragma once
#ifndef CALC_H
#define CALC_H

#include <Arduino.h>
#include <math.h>
#include "01_common.h"

// --- 1. PHYSIK & MATHEMATIK ---

// Taupunkt-Berechnung
inline float berechneTaupunkt(float t, float h) {
  if (t <= 0 && h <= 0) return 0;
  float a = 17.27;
  float b = 237.7;
  float alpha = ((a * t) / (b + t)) + log(h / 100.0);
  return (b * alpha) / (a - alpha);
}

// Absolute Feuchte in g/m
inline float berechneAbsFeuchte(float temp, float hum) {
  return (6.112 * exp((17.67 * temp) / (temp + 243.5)) * hum * 2.1674) / (273.15 + temp);
}
// --- 2. ZEIT-RECHNEREI ---

// Diese Funktion brauchen wir eigentlich nicht mehr als "Ersatzuhr", 
// aber wir behalten sie als Sicherheitsanker fuer den allerersten Start.
inline String getManuelleUhrzeit() {
  char puffer[10];
  sprintf(puffer, "%02d:%02d", manuelleStunde, manuelleMinute);
  return String(puffer);
}
/**
 * Die zentrale Uhrzeit-Logik.
 * Sie fragt IMMER den internen ESP-Taktgeber ab.
 */
inline String getUhrzeit() {
    struct tm timeinfo;
    
    // Holt die Zeit aus dem internen RTC-Speicher des ESP32
    if (getLocalTime(&timeinfo)) {
        char zeitString[10];
        sprintf(zeitString, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
        return String(zeitString);
    }
    
    // Falls der interne Taktgeber noch voellig leer ist (nach Reboot ohne Netz)
    return getManuelleUhrzeit(); 
}
// Deine Wunsch-Anzeige fuer den INFO-Screen (Jahr / Tag / Stunde / Minute)
inline String getSystemUptimeFormatted() {
  unsigned long gesamtSekunden = millis() / 1000;
  
  int jahre = gesamtSekunden / 31536000;
  int tage = (gesamtSekunden % 31536000) / 86400;
  int stunden = (gesamtSekunden % 86400) / 3600;
  int minuten = (gesamtSekunden % 3600) / 60;

  char puffer[32];
  if (jahre > 0) {
    sprintf(puffer, "%dJ %dT %02dh", jahre, tage, stunden);
  } else if (tage > 0) {
    sprintf(puffer, "%dT %02dh %02dm", tage, stunden, minuten);
  } else {
    sprintf(puffer, "%02dh %02dm", stunden, minuten);
  }
  return String(puffer);
}

#endif // CALC_H
