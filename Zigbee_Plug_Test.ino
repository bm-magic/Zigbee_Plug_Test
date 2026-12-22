
#include <Arduino.h>
#include <Zigbee.h>
#include <string.h>

#include "esp_zigbee.h"
#include "ezbee/core.h"
#include "ezbee/zdo/zdo_bind_mgmt.h"
#include "ezbee/zdo/zdo_dev_srv_disc.h"



#ifndef ZIGBEE_MODE_ZCZR
#error "Bitte Zigbee Mode ZCZR einstellen!"
#endif

#include "01_common.h"
#include "02_hardware.h"

LGFX lcd;

#include "04_sensor.h"
#include "05_sd_tools.h"
#include "06_graphics.h"
#include "07_touch.h"

#include "11_zig_coor.h"
#include "13_zig_plug.h"
#include "12_zig_dev.h"

// ==========================================
// GEMEINSAMER ZIGBEE-CALLBACK
// ==========================================
static uint32_t pairingEnde = 0;
static void gemeinsamerZclCallback(
    ezb_zcl_core_action_callback_id_t callback_id,
    void *message
) {
  // Sensorverarbeitung
  zcl_action_handler(callback_id, message);

  // Steckdosenverarbeitung
  plugMesswertCallback(callback_id, message);
}

void zigbee_set_user_zcl_action_handler(
    ezb_zcl_core_action_callback_t handler
);

/* --------------------------------------------------
   SETUP
   -------------------------------------------------- */

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("================================");
  Serial.println(" ESP32-C6 Sensor-System");
  Serial.println(" SHT40 / BME680 / WF_ZTH01");
  Serial.println(" Zigbee Coordinator - Kanal 12");
  Serial.println("================================");

  // Hardware und lokale Sensoren
  initHardware();
  initSensor();

  // SD-Karte
  initStatsSD();
  testStatsSDReadWrite();

// Display und Touch
drawInitScreen();
drawSDStatus();
drawBottomButtons();
initTouch();

  // I2C-Sensoren
  scanI2CBus();
  drawI2CScanResult();

  readSensorsNow();
  drawSensorValues();


  // -----------------------------------------------
  // ZIGBEE COORDINATOR STARTEN
  // -----------------------------------------------

  Serial.println();
  Serial.println("[ZIGBEE] Initialisierung...");

  Zigbee.setPrimaryChannelMask(
      1UL << ZB_CHANNEL
  );

  if (!Zigbee.role(
          ZIGBEE_COORDINATOR,
          ERASE_NVS_ONCE
      )) {
    Serial.println("[FEHLER] Zigbee.role()");
    return;
  }

  ezb_app_signal_add_handler(
      join_tracker_signal_handler
  );

  zbGateway.setManufacturerAndModel(
      "Test",
      "ESP32-C6-WF-ZTH01"
  );

  Zigbee.addEndpoint(&zbGateway);

  Serial.printf(
      "[PLUG] On/Off-Client im Gateway: %s\n",
      zbGateway.onOffClientVorhanden() ? "JA" : "NEIN"
  );

  // Zigbee-Debug-Ausgabe aktivieren
    Zigbee.setDebugMode(false);

  Serial.println("[ZIGBEE] Zigbee.begin()...");

  zigbee_set_user_zcl_action_handler(
    gemeinsamerZclCallback
);
  if (!Zigbee.begin()) {
    Serial.println("[FEHLER] Zigbee.begin()");
    return;
  }

  // Gateway-Endpunkt pruefen
  // Gateway-Endpunkt pruefen
  Serial.printf(
      "[PLUG] Gateway-Endpunkt bereit: %s\n",
      zbGateway.isEpReady() ? "JA" : "NEIN"
  );

  // IEEE-Adresse des Coordinators ermitteln
  ezb_get_extended_address(
      &coordinatorIeeeAddress
  );

  Serial.print("[INFO] Coordinator IEEE-Adresse: ");

  for (int i = 0; i < 8; i++) {
    Serial.printf(
      "%02X",
      (unsigned)coordinatorIeeeAddress.u8[i]
    );

    if (i < 7) Serial.print(":");
  }

  Serial.println();

  Serial.println("[INFO] Messwert-Callback registriert");
  Serial.println("[INFO] Coordinator gestartet");
  zeigeZigbeeNachbarn();
  plugAdresseAbfragen();
}

/* --------------------------------------------------
   LOOP
   -------------------------------------------------- */

void loop() {


  // -----------------------------------------------
  // TOUCH UND DISPLAY
  // -----------------------------------------------

  static uint32_t lastAlive = 0;

  if (millis() - lastAlive >= 2000) {
    lastAlive = millis();
    //Serial.println("[ALIVE] ESP32 laeuft");
  }

//  updateHeartbeat(); // grüner Punkt, als Lebenszeichen

  updateTouch();

  // Touch-Bedienung: nur einmal pro Fingertipp
  static bool touchVorher = false;

  if (touchGedrueckt && !touchVorher) {

    // Pairing-Taste links auf der Hauptseite
    if (currentPage == 0 &&
        touchX >= 5 && touchX <= 77 &&
        touchY >= 282 && touchY <= 314) {

Serial.println("[PAIRING] Netzwerk wird geoeffnet");
Zigbee.openNetwork(PERMIT_JOIN_SEC);

pairingAktiv = true;
pairingEnde = millis() + (uint32_t)PERMIT_JOIN_SEC * 1000UL;

drawPairingButton(true);
    }

    // Kanal-Scan-Taste in der Mitte
    else if (currentPage == 0 &&
             touchX >= 84 && touchX <= 156 &&
             touchY >= 282 && touchY <= 314) {

      Serial.println("[KANALSCAN] Taste gedrueckt");

      showPage(3);
      starteFunkkanalMessung();
    }

    // Plug-Taste rechts auf der Hauptseite
    else if (currentPage == 0 &&
             touchX >= 163 && touchX <= 235 &&
             touchY >= 282 && touchY <= 314) {

      showPage(2);
    }

    // EIN-Taste
    else if (currentPage == 2 &&
             touchX >= 10 && touchX <= 115 &&
             touchY >= 100 && touchY <= 150) {

      Serial.println("[PLUG] EIN gedrueckt");
      plugEinschalten();
    }

    // AUS-Taste
    else if (currentPage == 2 &&
             touchX >= 125 && touchX <= 230 &&
             touchY >= 100 && touchY <= 150) {

      Serial.println("[PLUG] AUS gedrueckt");
      plugAusschalten();
    }

    // Zurueck-Taste auf der Plug-Seite
    else if (currentPage == 2 &&
             touchX >= 10 && touchX <= 115 &&
             touchY >= 282 && touchY <= 314) {

      showPage(0);
    }

    // Zurueck-Taste auf der Kanalscan-Seite
    else if (currentPage == 3 &&
             touchX >= 10 && touchX <= 115 &&
             touchY >= 282 && touchY <= 314) {

      showPage(0);
    }
  }

touchVorher = touchGedrueckt;

if (pairingAktiv &&
    (int32_t)(millis() - pairingEnde) >= 0) {

  pairingAktiv = false;

  Serial.println("[PAIRING] Zeit abgelaufen");

  if (currentPage == 0) {
    drawPairingButton(false);
  }
}

drawTouchMarker(
    touchX,
    touchY,
    touchGedrueckt
);

  // Fertige Kanalmessung anzeigen
  if (kanalScanFertig && currentPage == 3) {
    drawKanalScanErgebnisse();
  }
static uint16_t letzteLeistung = 65535;

if (currentPage == 2 &&
    plugMesswerteVorhanden &&
    plugLeistung != letzteLeistung) {

  letzteLeistung = plugLeistung;
  drawPlugMesswerte();
}

  zeigeFunkkanalErgebnisse();

  // -----------------------------------------------
  // LOKALE SENSOREN UND DISPLAY AKTUALISIEREN
  // -----------------------------------------------

  static uint32_t lastSensorDraw = 0;

  uint32_t now = millis();

  if (now - lastSensorDraw >= SENSOR_INTERVALL_MS) {
    lastSensorDraw = now;

    readSensorsNow();
    drawSensorValues();
  }

  // -----------------------------------------------
  // ZIGBEE BATTERIEABFRAGE
  // -----------------------------------------------

  uint16_t address = sensorAddress;

  if (batteryReadPending && address != 0xFFFF) {
    batteryReadPending = false;

    Serial.printf(
        "[INFO] Batterieabfrage fuer Sensor 0x%04X\n",
        address
    );

    readSensorAttribute(
        address,
        CLUSTER_POWER,
        ATTR_BATTERY_PERCENT
    );
  }


  // -----------------------------------------------
  // NEUER SENSOR ODER ERNEUTER JOIN
  // -----------------------------------------------

  if (address != 0xFFFF &&
      address != lastQueriedAddress) {

    lastQueriedAddress = address;

    Serial.println(
        "[INFO] Sensor erkannt. Starte Abfrage..."
    );

    delay(2000);

    Serial.println("[INFO] Erstelle Bindung fuer Temperatur...");
    bindSensorCluster(address, CLUSTER_TEMP);
    delay(500);

    Serial.println("[INFO] Erstelle Bindung fuer Luftfeuchtigkeit...");
    bindSensorCluster(address, CLUSTER_HUM);

    delay(1000);

    Serial.println("[INFO] Konfiguriere automatisches Reporting...");
    configureSensorReporting(address, CLUSTER_TEMP);
    delay(300);

    configureSensorReporting(address, CLUSTER_HUM);
    delay(500);

    readSensorReportingConfig(address, CLUSTER_TEMP);
    delay(300);

    readSensorReportingConfig(address, CLUSTER_HUM);
    delay(500);

    querySensor(address);

    lastQuery = millis();
    queryPending = false;
  }


  // -----------------------------------------------
  // ALLE 30 SEKUNDEN ERNEUT ABFRAGEN
  // -----------------------------------------------

  if (lastQueriedAddress != 0xFFFF &&
      millis() - lastQuery >= 30000UL) {

    lastQuery = millis();
    querySensor(lastQueriedAddress);
  }

  delay(10);
  static unsigned long letzteLqiAbfrage = 0;

  if (millis() - letzteLqiAbfrage >= 15000) {
    letzteLqiAbfrage = millis();
    zeigeZigbeeNachbarn();
  }


// -----------------------------------------------
// LEISTUNGSMESSUNG 10 SEKUNDEN NACH EIN/AUS
// -----------------------------------------------

if (plugMessung2Geplant &&
    (int32_t)(millis() - plugMessung2Zeit) >= 0) {

  plugMessung2Geplant = false;

  Serial.println("[POWER] Messung nach 10 Sekunden...");
  plugWirkleistungAbfragen();
}

  // -----------------------------------------------
  // EINMALIGE POWER-MONITOR-TESTABFRAGE
  // -----------------------------------------------

  static bool powerAbfrageGestartet = false;

  if (plugBereit && !powerAbfrageGestartet) {
    powerAbfrageGestartet = true;

    Serial.println("[POWER] Starte erste Leistungsmessung...");
    plugWirkleistungAbfragen();
  }
}

// ---EOF ---ZIGBEE_PLUG_TEST_INO

