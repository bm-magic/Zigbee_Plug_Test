#pragma once
#ifndef HARDWARE_H
#define HARDWARE_H

#include <Arduino.h>
#include <LovyanGFX.hpp>

// --- PIN-BELEGUNG ILI9341 + SD-Slot ---
#define TFT_SCK   22    // + SD_SCK
#define TFT_MOSI  21    // + SD_MOSI 
#define TFT_MISO  23    // + SD_MISO
#define TFT_DC    20
#define TFT_CS    18
#define TFT_RST   19
#define TFT_BL     0    // LED Hintergrund...weil Pin 10 defekt
#define SD_CS     15    // SD_Chip Select

// --- PIN-BELEGUNG ILI 9341 Touch ---
#define T_CLK      3    // Touch SCK
#define T_DIN      2    // Touch MOSI
#define T_DO       1    // Touch MISO
#define T_CS       7    // Touch Chip Select
#define T_IRQ     12    // Touch Interrupt

// --- I2C Pins (Sensoren) ---
#define SDA_PIN    4
#define SCL_PIN    5
#define I2C_SDA    SDA_PIN
#define I2C_SCL    SCL_PIN

#define NEOPIXEL_PIN 8  // Status-LED
#define RELAIS_PIN 11   // Relais-Steuerung


// --- KALIBRIERWERTE Touch---
static const int TOUCH_X_MIN = 150;
static const int TOUCH_X_MAX = 3850;
static const int TOUCH_Y_MIN = 3900;
static const int TOUCH_Y_MAX = 350;

// --- LOVYANGFX KLASSE (ILI9341 am gemeinsamen SPI2_HOST) ---
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _panel_instance;
  lgfx::Bus_SPI       _bus_instance;
  lgfx::Light_PWM     _light_instance;

public:
  LGFX() {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host   = SPI2_HOST;
      cfg.spi_mode   = 0;
      cfg.freq_write = 20000000;
      cfg.freq_read  = 16000000;
      cfg.pin_sclk   = TFT_SCK;
      cfg.pin_mosi   = TFT_MOSI;
      cfg.pin_miso   = TFT_MISO;
      cfg.pin_dc     = TFT_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }

    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs           = TFT_CS;
      cfg.pin_rst          = TFT_RST;
      cfg.pin_busy         = -1;
      cfg.panel_width      = 240;
      cfg.panel_height     = 320;
      cfg.offset_x         = 0;
      cfg.offset_y         = 0;
      cfg.dummy_read_pixel = 8;
      cfg.readable         = true;
      cfg.invert           = false;
      cfg.rgb_order        = false;
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = true;
      _panel_instance.config(cfg);
    }

    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = TFT_BL;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }

    setPanel(&_panel_instance);
  }
};

extern LGFX lcd;

inline void initHardware() {
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  pinMode(T_CS, OUTPUT);
  digitalWrite(T_CS, HIGH);
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
}

#endif // HARDWARE_H
