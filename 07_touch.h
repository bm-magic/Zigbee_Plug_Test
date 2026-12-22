#pragma once
#ifndef TOUCH_H
#define TOUCH_H

#include <Arduino.h>
#include "01_common.h"
#include "02_hardware.h"

#ifndef TOUCH_BB_CLK
#define TOUCH_BB_CLK 3
#endif
#ifndef TOUCH_BB_MOSI
#define TOUCH_BB_MOSI 2
#endif
#ifndef TOUCH_BB_MISO
#define TOUCH_BB_MISO 1
#endif

inline uint16_t touchRawX      = 0;
inline uint16_t touchRawY      = 0;
inline int      touchX         = -1;
inline int      touchY         = -1;
inline bool     touchGedrueckt = false;

inline void touchBbReleaseSharedCs() {
#ifdef TFT_CS
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
#endif
#ifdef SD_CS
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
#endif
}

inline uint8_t touchBbTransferByte(uint8_t tx) {
  uint8_t rx = 0;
  for (int bit = 7; bit >= 0; --bit) {
    digitalWrite(TOUCH_BB_MOSI, (tx & (1U << bit)) ? HIGH : LOW);
    delayMicroseconds(2);
    digitalWrite(TOUCH_BB_CLK, HIGH);
    delayMicroseconds(2);
    rx = static_cast<uint8_t>((rx << 1) | (digitalRead(TOUCH_BB_MISO) ? 1U : 0U));
    digitalWrite(TOUCH_BB_CLK, LOW);
    delayMicroseconds(2);
  }
  digitalWrite(TOUCH_BB_MOSI, LOW);
  return rx;
}

inline uint16_t readXptChannel(uint8_t cmd) {
  touchBbReleaseSharedCs();
  digitalWrite(T_CS, LOW);
  delayMicroseconds(3);

  touchBbTransferByte(cmd);
  uint8_t msb = touchBbTransferByte(0x00);
  uint8_t lsb = touchBbTransferByte(0x00);

  delayMicroseconds(3);
  digitalWrite(T_CS, HIGH);
  delayMicroseconds(3);

  return static_cast<uint16_t>(((static_cast<uint16_t>(msb) << 8) | lsb) >> 3) & 0x0FFF;
}

inline void initTouch() {
  touchBbReleaseSharedCs();

  pinMode(T_CS, OUTPUT);
  digitalWrite(T_CS, HIGH);
  pinMode(TOUCH_BB_CLK, OUTPUT);
  digitalWrite(TOUCH_BB_CLK, LOW);
  pinMode(TOUCH_BB_MOSI, OUTPUT);
  digitalWrite(TOUCH_BB_MOSI, LOW);
  pinMode(TOUCH_BB_MISO, INPUT);

#ifdef T_IRQ
  pinMode(T_IRQ, INPUT_PULLUP);
#endif

  touchRawX = 0;
  touchRawY = 0;
  touchX = -1;
  touchY = -1;
  touchGedrueckt = false;

  Serial.printf("[TOUCH] Bit-Banging aktiv (CLK=%d, MOSI=%d, MISO=%d, CS=%d)\n",
                TOUCH_BB_CLK, TOUCH_BB_MOSI, TOUCH_BB_MISO, T_CS);
}

inline void updateTouch() {
  static uint32_t lastTouchPoll = 0;
  static uint32_t lastDiagLog   = 0;
  static int      lastIrqState  = -1;

  uint32_t now = millis();
  if (now - lastTouchPoll < 30) {
    return;
  }
  lastTouchPoll = now;

  uint16_t rx = readXptChannel(0x90);
  uint16_t ry = readXptChannel(0xD0);

#ifdef T_IRQ
  int irqState = digitalRead(T_IRQ);
#else
  int irqState = -1;
#endif

  bool valid = (rx > 50 && rx < 4050 && ry > 50 && ry < 4050);

  if (valid) {
    touchRawX = rx;
    touchRawY = ry;
    touchX = map(static_cast<int>(ry), TOUCH_X_MIN, TOUCH_X_MAX, 0, lcd.width() - 1);
    touchY = map(static_cast<int>(rx), TOUCH_Y_MIN, TOUCH_Y_MAX, 0, lcd.height() - 1);
    touchGedrueckt = true;

//    Serial.printf("[TOUCH] Raw X=%u, Y=%u | IRQ=%d -> X=%d, Y=%d\n",
//                  touchRawX, touchRawY, irqState, touchX, touchY);

  } else {
    touchGedrueckt = false;
    if (irqState != lastIrqState || (now - lastDiagLog >= 500)) {
      lastDiagLog = now;
//      Serial.printf("[TOUCH-DIAG] rx=%u, ry=%u, IRQ=%d\n", rx, ry, irqState);
    }
  }

  lastIrqState = irqState;
}

#endif // TOUCH_H
