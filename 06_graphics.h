
#pragma once
#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <Arduino.h>
#include "01_common.h"
#include "02_hardware.h"

// Messwerte aus dem Zigbee-Kanalscan
extern int8_t kanalEnergie[16];
extern bool kanalGemessen[16];

// Messwerte der Zigbee-Steckdose
extern volatile uint16_t plugSpannung;
extern volatile uint16_t plugStrom;
extern volatile uint16_t plugLeistung;
extern volatile bool plugMesswerteVorhanden;

inline uint8_t currentPage = 0;

inline void drawInitScreen() {
  lcd.init();
  lcd.setRotation(2);
  lcd.setBrightness(200);
  lcd.fillScreen(TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 8);
  lcd.println("ESP32-C6 SENSOR SYSTEM");

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 23);
  lcd.println("I2C Scan...");
}

inline void drawMainPage() {
  lcd.fillScreen(TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 8);
  lcd.println("ESP32-C6 SENSOR SYSTEM");

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 23);
  lcd.println("I2C Scan...");
}
inline void drawI2CScanResult() {
  int yPos = 38;

  lcd.setTextSize(1);

  if (i2cGeraeteAnzahl == 0) {
    lcd.setCursor(10, yPos);
    lcd.setTextColor(TFT_RED, TFT_BLACK);
    lcd.println("Keine I2C-Geraete!");
    return;
  }

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);

  if (sht40Gefunden) {
    lcd.setCursor(10, yPos);
    lcd.printf("SHT40: 0x%02X", ADDR_SHT40);
    yPos += 12;
  }

  if (bme680Gefunden) {
    lcd.setCursor(10, yPos);
    lcd.printf("BME680: 0x%02X", ADDR_BME680);
  }
}

inline void drawSensorValues() {
  if (currentPage != 0) return;

  lcd.fillRect(10, 64, 220, 180, TFT_BLACK);
  lcd.setTextSize(1);

  int y = 68;

  // SHT40
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, y);
  lcd.println("--- SHT40 ---");
  y += 13;

  if (sht40Ok) {
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.printf("Temp: %.2f C", tempInnen);
    y += 12;

    lcd.setCursor(10, y);
    lcd.printf("Feuchte: %.1f %%", humInnen);
    y += 12;

    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.printf("Taupunkt: %.2f C", taupunktC);
  } else {
    lcd.setTextColor(TFT_RED, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.println("Nicht aktiv / Fehler");
  }

  y += 16;

  // BME680
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, y);
  lcd.println("--- BME680 ---");
  y += 13;

  if (bme680Ok) {
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.printf("Temp: %.2f C", bmeTempC);
    y += 12;

    lcd.setCursor(10, y);
    lcd.printf("Druck: %.1f hPa", druckHpa);
    y += 12;

    lcd.setCursor(10, y);
    lcd.printf("Gas: %u kOhm", gasAdc);
  } else {
    lcd.setTextColor(TFT_RED, TFT_BLACK);
    lcd.setCursor(10, y);
    lcd.println("Nicht aktiv / Fehler");
  }

  y += 16;

  // WF_ZTH01
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, y);
  lcd.println("--- WF_ZTH01 ZIGBEE ---");
  y += 13;

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);

  lcd.setCursor(10, y);
  if (zigTempOk) {
    lcd.printf("Temp: %.1f C", zigTempC);
  } else {
    lcd.print("Temp: --");
  }
  y += 12;

  lcd.setCursor(10, y);
  if (zigHumOk) {
    lcd.printf("Feuchte: %.1f %%", zigHum);
  } else {
    lcd.print("Feuchte: --");
  }
  y += 12;

  lcd.setCursor(10, y);
  if (zigBatteryOk) {
    lcd.printf("Batterie: %u %%", zigBattery);
  } else {
    lcd.print("Batterie: --");
  }
}
/*  Grüner Punkt als Lebenszeichen
inline void updateHeartbeat() {
  if (currentPage != 0) return;

  static uint32_t lastTick = 0;

  if (millis() - lastTick >= 1000) {
    lastTick = millis();
    lcd.fillCircle(220, 264, 5,
      (millis() / 1000) % 2 ? TFT_GREEN : TFT_BLACK);
  }
}
*/
inline void drawSDStatus() {
  if (currentPage != 0) return;

  lcd.fillRect(10, 248, 200, 18, TFT_BLACK);
  lcd.drawFastHLine(10, 244, 220, TFT_DARKGREY);

  lcd.setTextSize(1);
  lcd.setCursor(10, 252);
  lcd.setTextColor(sdOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
  lcd.printf("SD: %s", sdTestInfo);
}
inline void drawPairingButton(bool aktiv) {
  uint16_t hintergrund = aktiv ? TFT_GREEN : TFT_DARKGREEN;
  uint16_t rahmen = aktiv ? TFT_WHITE : TFT_GREEN;

  lcd.fillRoundRect(5, 282, 72, 32, 6, hintergrund);
  lcd.drawRoundRect(5, 282, 72, 32, 6, rahmen);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, hintergrund);
  lcd.setCursor(17, 294);
  lcd.print("Pairing");
}
inline bool pairingAktiv = false;
inline void drawBottomButtons() {
  // Pairing-Taste links
    drawPairingButton(pairingAktiv);

  // Kanal-Scan-Taste in der Mitte
  lcd.fillRoundRect(84, 282, 72, 32, 6, TFT_DARKCYAN);
  lcd.drawRoundRect(84, 282, 72, 32, 6, TFT_CYAN);

  lcd.setTextColor(TFT_WHITE, TFT_DARKCYAN);
  lcd.setCursor(94, 294);
  lcd.print("Kanal");

  // Plug-Taste rechts
  lcd.fillRoundRect(163, 282, 72, 32, 6, TFT_DARKCYAN);
  lcd.drawRoundRect(163, 282, 72, 32, 6, TFT_CYAN);

  lcd.setTextColor(TFT_WHITE, TFT_DARKCYAN);
  lcd.setCursor(183, 294);
  lcd.print("Plug");
}

inline void drawTouchTestPage() {
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(4, 4, lcd.width() - 8, lcd.height() - 8, TFT_DARKGREY);

  lcd.setTextSize(2);
  lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(14, 14);
  lcd.println("Touch Testseite");

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_SILVER, TFT_BLACK);
  lcd.setCursor(14, 42);
  lcd.println("Tippen = Punkt setzen");
  lcd.setCursor(14, 56);
  lcd.println("Oben rechts tippen = Zurueck");

  lcd.drawRect(175, 8, 56, 22, TFT_YELLOW);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(183, 15);
  lcd.println("SENSOR");
}


inline void drawKanalScanPage() {
  lcd.fillScreen(TFT_BLACK);
  lcd.fillRect(80, 275, 80, 45, TFT_BLACK);

  // Ueberschrift im Stil der Hauptseite
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 8);
  lcd.println("ZIGBEE KANALSCAN");

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 23);
  lcd.println("Messung wird vorbereitet...");

  // Trennlinie
  lcd.drawFastHLine(10, 40, 220, TFT_DARKGREY);

  // Statusbereich
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, 52);
  lcd.println("SCAN LAEUFT");

  // Platz fuer 16 Kanalwerte
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 72);
  lcd.println("Kanal       Energie");

  // Zurueck-Taste
  lcd.fillRoundRect(10, 282, 105, 32, 6, TFT_DARKGREEN);
  lcd.drawRoundRect(10, 282, 105, 32, 6, TFT_GREEN);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
  lcd.setCursor(25, 291);
  lcd.print("Zurueck");
}

inline void drawKanalScanErgebnisse() {

  lcd.fillRect(10, 20, 220, 250, TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 8);
  lcd.println("ZIGBEE KANALSCAN");

  lcd.setTextColor(TFT_GREEN, TFT_BLACK);
  lcd.setCursor(10, 52);
  lcd.println("MESSUNG BEENDET");

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.setCursor(10, 72);
  lcd.println("Kanal       Energie");

  // Ruhigsten gemessenen Kanal suchen
  int besterIndex = -1;
  int besterWert = 127;

  for (int i = 0; i < 16; i++) {
    if (kanalGemessen[i] &&
        kanalEnergie[i] < besterWert) {
      besterWert = kanalEnergie[i];
      besterIndex = i;
    }
  }

  // Alle 16 Kanaele anzeigen
  for (int i = 0; i < 16; i++) {

    int y = 88 + i * 11;

    if (!kanalGemessen[i]) {
      lcd.setTextColor(TFT_RED, TFT_BLACK);
      lcd.setCursor(10, y);
      lcd.printf("%2d     keine Messung", i + 11);
    }
    else {
      if (i == besterIndex) {
        lcd.setTextColor(TFT_GREEN, TFT_BLACK);
      } else {
        lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      }

      lcd.setCursor(10, y);
      lcd.printf("%2d          %4d dBm",
                 i + 11, kanalEnergie[i]);
    }
  }
}
inline void drawPlugMesswerte() {
  lcd.fillRect(10, 170, 220, 90, TFT_BLACK);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(10, 175);
  lcd.println("--- STROMMESSUNG ---");

  lcd.setTextColor(TFT_WHITE, TFT_BLACK);

  if (plugMesswerteVorhanden) {
    lcd.setCursor(10, 195);
    lcd.printf("Spannung:  %u V",
               (unsigned)plugSpannung);

    lcd.setCursor(10, 215);
    lcd.printf("Strom:     %.3f A",
               plugStrom / 1000.0f);

    lcd.setCursor(10, 235);
    lcd.printf("Leistung:  %u W",
               (unsigned)plugLeistung);
  } else {
    lcd.setCursor(10, 205);
    lcd.println("Noch keine Messwerte");
  }
}

inline void showPage(uint8_t page) {
  currentPage = page;

  if (currentPage == 1) {
    drawTouchTestPage();

  } else if (currentPage == 3) {
    drawKanalScanPage();

  } else if (currentPage == 2) {
    lcd.fillScreen(TFT_BLACK);

    lcd.setTextSize(2);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.setCursor(35, 25);
    lcd.println("Steckdose");

    // EIN-Taste
    lcd.fillRoundRect(10, 100, 105, 50, 6, TFT_DARKGREEN);
    lcd.drawRoundRect(10, 100, 105, 50, 6, TFT_GREEN);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    lcd.setCursor(40, 117);
    lcd.print("EIN");

    // AUS-Taste
    lcd.fillRoundRect(125, 100, 105, 50, 6, TFT_MAROON);
    lcd.drawRoundRect(125, 100, 105, 50, 6, TFT_RED);
    lcd.setTextColor(TFT_WHITE, TFT_MAROON);
    lcd.setCursor(155, 117);
    lcd.print("AUS");

    drawPlugMesswerte();

    // ZURUECK-Taste
    lcd.fillRoundRect(10, 282, 105, 32, 6, TFT_DARKGREEN);
    lcd.drawRoundRect(10, 282, 105, 32, 6, TFT_GREEN);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    lcd.setCursor(25, 291);
    lcd.print("Zurueck");

} else {
  drawMainPage();
  drawI2CScanResult();
  drawSensorValues();
  drawSDStatus();
  drawBottomButtons();
}
}

inline void restoreAreaBehindMarker(int x, int y) {
  lcd.fillRect(x - 6, y - 6, 13, 13, TFT_BLACK);

  if (currentPage == 2) {
    showPage(2);
    return;
  }
  if (currentPage == 3) {
    showPage(3);
    drawKanalScanErgebnisse();
    return;
  }
  if (currentPage == 0) {
    if (y >= 64 && y <= 276) {
      drawSensorValues();
} else if (y > 276) {
  drawSDStatus();
  drawBottomButtons();
}
  }
}

inline void drawTouchMarker(int x, int y, bool active) {
  static int lastX = -1;
  static int lastY = -1;
  static bool wasActive = false;

  if (!active) {
    if (wasActive && lastX >= 0 && lastY >= 0) {
      restoreAreaBehindMarker(lastX, lastY);
      lastX = -1;
      lastY = -1;
      wasActive = false;
    }
    return;
  }

  if (x < 0) x = 0;
  if (x >= lcd.width()) x = lcd.width() - 1;
  if (y < 0) y = 0;
  if (y >= lcd.height()) y = lcd.height() - 1;

  if (wasActive && (lastX != x || lastY != y)) {
    restoreAreaBehindMarker(lastX, lastY);
  }

  lcd.fillCircle(x, y, 5, TFT_YELLOW);
  lcd.drawCircle(x, y, 5, TFT_RED);

  lastX = x;
  lastY = y;
  wasActive = true;
}

inline void drawPageTouchMarker(int x, int y, bool active) {
  drawTouchMarker(x, y, active);
}

#endif // GRAPHICS_H

