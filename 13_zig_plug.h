
#ifndef ZIG_PLUG_H
#define ZIG_PLUG_H
#include "ezbee/zcl/cluster/on_off.h"
#include "ezbee/error.h"
#include "ezbee/zcl/zcl_general_cmd.h"

// Zusatz-Callback aus ZigbeeHandlers.cpp
void zigbee_set_user_zcl_action_handler(
  ezb_zcl_core_action_callback_t handler
);

// ==========================================
// ZIGBEE SMART PLUG
// ==========================================

// Dauerhafte IEEE-Adresse unserer Steckdose
static const uint8_t PLUG_IEEE_ADDRESS[8] = {
  0xA3, 0x97, 0x1B, 0x60,
  0x2B, 0xD5, 0xB3, 0x70
};

static uint16_t plugAddress = 0xFFFF;
static uint8_t plugEndpoint = 0;

static bool plugErkannt = false;
static bool plugEin = false;
static bool plugBereit = false;
// ==========================================
// GESPEICHERTE LEISTUNGSMESSWERTE
// ==========================================

volatile uint16_t plugSpannung = 0;
volatile uint16_t plugStrom = 0;
volatile uint16_t plugLeistung = 0;

volatile bool plugMesswerteVorhanden = false;

// ==========================================
// EMPFAENGER FUER POWER-MONITOR-ANTWORTEN
// ==========================================

static void plugMesswertCallback(
    ezb_zcl_core_action_callback_id_t callback_id,
    void *message
) {
  Serial.println("[POWER-SPEICHER] Callback erreicht");

  if (callback_id != EZB_ZCL_CORE_READ_ATTR_RSP_CB_ID ||
      message == nullptr) {
    return;
  }

  auto *antwort =
    (ezb_zcl_cmd_read_attr_rsp_message_t *)message;

  // Nur Messwerte unserer Steckdose übernehmen
  if (antwort->info.cluster_id != 0x0B04 ||
      antwort->in.header == nullptr ||
      antwort->in.header->src_addr.addr_mode != EZB_ADDR_MODE_SHORT ||
      antwort->in.header->src_addr.u.short_addr != plugAddress) {
    return;
  }

  bool spannungNeu = false;
  bool stromNeu = false;
  bool leistungNeu = false;

  auto *attribut = antwort->in.variables;

  while (attribut != nullptr) {
    if (attribut->status == EZB_ZCL_STATUS_SUCCESS &&
        attribut->attr_type == 0x21 &&
        attribut->attr_value != nullptr) {

      uint16_t rohwert = 0;
      memcpy(&rohwert, attribut->attr_value, sizeof(rohwert));

      if (attribut->attr_id == 0x0505) {
        plugSpannung = rohwert;
        spannungNeu = true;
      }
      else if (attribut->attr_id == 0x0508) {
        plugStrom = rohwert;
        stromNeu = true;
      }
      else if (attribut->attr_id == 0x050B) {
        plugLeistung = rohwert;
        leistungNeu = true;
      }
    }

    attribut = attribut->next;
  }

  if (spannungNeu && stromNeu && leistungNeu) {
    plugMesswerteVorhanden = true;

    Serial.printf(
      "[POWER-SPEICHER] Spannung: %u | Strom: %u | Leistung: %u\n",
      (unsigned)plugSpannung,
      (unsigned)plugStrom,
      (unsigned)plugLeistung
    );
  }
}
// Erkennt die Steckdose anhand ihrer IEEE-Adresse.
static void plugEndpunkteAbfragen();
static bool zigbeePlugHandleJoin(
    const ezb_zdo_signal_device_annce_params_t *params
) {
  if (!params) return false;

  // IEEE-Adresse vergleichen
  for (uint8_t i = 0; i < 8; i++) {
    if (params->device_addr.u8[i] != PLUG_IEEE_ADDRESS[i]) {
      return false;
    }
  }

  // Unsere Steckdose wurde erkannt
  plugAddress = params->short_addr;
  plugErkannt = true;
  plugEndpoint = 0;
  plugBereit = false;

  // Endpunkte der neu erkannten Steckdose abfragen
  plugEndpunkteAbfragen();
  Serial.printf(
    "[ZB] Smart Plug erkannt! Kurzadresse: 0x%04X\n",
    plugAddress
  );

  return true;
}
// Vorab-Ankuendigung der Abfragefunktion
static void plugSimpleDescAbfragen(uint8_t endpoint);
static void plugEndpunkteAbfragen();


// Rückmeldung zur Gerätebeschreibung
static void plugSimpleDescCallback(
    const ezb_zdo_simple_desc_req_result_t *result,
    void *user_ctx
) {
  if (!result || !result->rsp) {
    Serial.println("[PLUG] Keine Gerätebeschreibung erhalten!");
    return;
  }

  if (result->error != EZB_ERR_NONE ||
      result->rsp->status != 0) {
    Serial.println("[PLUG] Gerätebeschreibung fehlgeschlagen!");
    return;
  }

  const ezb_af_simple_desc_t *desc = &result->rsp->desc;

  Serial.printf(
    "[PLUG] Gerätebeschreibung Endpunkt %u\n",
    desc->ep_id
  );

  Serial.printf(
    "[PLUG] Eingangs-Cluster: %u\n",
    desc->app_input_cluster_count
  );

  Serial.printf(
    "[PLUG] Ausgangs-Cluster: %u\n",
    desc->app_output_cluster_count
  );

  bool onOffGefunden = false;

  uint8_t gesamt = desc->app_input_cluster_count +
                   desc->app_output_cluster_count;

  for (uint8_t i = 0; i < gesamt; i++) {
    uint16_t cluster = desc->app_cluster_list[i];

    Serial.printf(
      "[PLUG] Cluster: 0x%04X%s\n",
      cluster,
      (i < desc->app_input_cluster_count)
        ? " (Eingang)"
        : " (Ausgang)"
    );

    if (i < desc->app_input_cluster_count &&
        cluster == 0x0006) {
      onOffGefunden = true;
      plugEndpoint = desc->ep_id;
    }
  }

  if (onOffGefunden) {
    Serial.println("[PLUG] On/Off-Cluster 0x0006 gefunden!");
    plugBereit = true;
  } else {
    Serial.println("[PLUG] Kein On/Off-Eingangscluster gefunden!");
  }
}


// Gerätebeschreibung eines Endpunkts abfragen
static void plugSimpleDescAbfragen(uint8_t endpoint) {

  ezb_zdo_simple_desc_req_t req = {};

  req.dst_nwk_addr = plugAddress;
  req.field.nwk_addr_of_interest = plugAddress;
  req.field.endpoint = endpoint;

  req.cb = plugSimpleDescCallback;
  req.user_ctx = nullptr;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    Serial.println("[PLUG] Zigbee-Lock nicht erhalten");
    return;
  }

  ezb_err_t result = ezb_zdo_simple_desc_req(&req);

  esp_zigbee_lock_release();

  Serial.printf(
    "[PLUG] Gerätebeschreibung gestartet: 0x%04X\n",
    (unsigned)result
  );
}

// Rückmeldung: aktive Endpunkte der Steckdose
static void plugActiveEpCallback(
    const ezb_zdo_active_ep_req_result_t *result,
    void *user_ctx
) {
  if (!result || !result->rsp) {
    Serial.println("[PLUG] Keine Endpunkt-Antwort!");
    return;
  }

  if (result->error != EZB_ERR_NONE ||
      result->rsp->status != 0) {
    Serial.println("[PLUG] Endpunkt-Abfrage fehlgeschlagen!");
    return;
  }

  uint8_t count = result->rsp->active_ep_count;

  Serial.printf(
    "[PLUG] Aktive Endpunkte: %u\n",
    count
  );

    for (uint8_t i = 0; i < count; i++) {
    Serial.printf(
      "[PLUG] Endpunkt: %u\n",
      result->rsp->active_ep_list[i]
    );
  }

  if (count > 0) {
    plugEndpoint = result->rsp->active_ep_list[0];
    plugSimpleDescAbfragen(plugEndpoint);
  }
}


// Aktive Endpunkte abfragen
static void plugEndpunkteAbfragen() {

  if (plugAddress == 0xFFFF) {
    Serial.println("[PLUG] Keine Kurzadresse vorhanden!");
    return;
  }

  ezb_zdo_active_ep_req_t req = {};

  req.dst_nwk_addr = plugAddress;
  req.field.nwk_addr_of_interest = plugAddress;

  req.cb = plugActiveEpCallback;
  req.user_ctx = nullptr;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    Serial.println("[PLUG] Zigbee-Lock nicht erhalten");
    return;
  }

  ezb_err_t result = ezb_zdo_active_ep_req(&req);

  esp_zigbee_lock_release();

  Serial.printf(
    "[PLUG] Endpunkt-Abfrage gestartet: 0x%04X\n",
    (unsigned)result
  );
}
// Rückmeldung auf die Adressabfrage
static void plugNwkAddrCallback(
    const ezb_zdo_nwk_addr_req_result_t *result,
    void *user_ctx
) {
  if (!result || !result->rsp) {
    Serial.println("[PLUG] Keine Adressantwort!");
    return;
  }

  if (result->error != EZB_ERR_NONE ||
      result->rsp->status != 0) {
    Serial.println("[PLUG] Steckdose nicht gefunden!");
    return;
  }

  plugAddress = result->rsp->nwk_addr_remote_dev;
  plugErkannt = true;

  Serial.printf(
    "[PLUG] Steckdose gefunden! Kurzadresse: 0x%04X\n",
    plugAddress
  );

  // Jetzt die Endpunkte der Steckdose abfragen
  plugEndpunkteAbfragen();
}

// Adressabfrage anhand der festen IEEE-Adresse
static void plugAdresseAbfragen() {

  ezb_zdo_nwk_addr_req_t req = {};

  req.dst_nwk_addr = 0xFFFD;

  memcpy(
    req.field.ieee_addr_of_interest.u8,
    PLUG_IEEE_ADDRESS,
    8
  );

  req.field.request_type = 0x00;
  req.field.start_index = 0;

  req.cb = plugNwkAddrCallback;
  req.user_ctx = nullptr;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    Serial.println("[PLUG] Zigbee-Lock nicht erhalten");
    return;
  }

  ezb_err_t result = ezb_zdo_nwk_addr_req(&req);

  esp_zigbee_lock_release();

  Serial.printf(
    "[PLUG] Adressabfrage gestartet: 0x%04X\n",
    (unsigned)result
  );
 }


// ==========================================
// LEISTUNGSMESSUNGEN NACH SCHALTVORGANG PLANEN
// ==========================================

static bool plugMessungGeplant = false;
static uint32_t plugMessungZeit = 0;

static bool plugMessung2Geplant = false;
static uint32_t plugMessung2Zeit = 0;

static void plugMessungPlanen() {
  plugMessung2Zeit = millis() + 10000;
  plugMessung2Geplant = true;
}


// ==========================================
// STECKDOSE EINSCHALTEN
// ==========================================

static void plugEinschalten() {

  if (!plugErkannt || plugAddress == 0xFFFF ||
      plugEndpoint == 0) {
    Serial.println("[PLUG] Steckdose noch nicht bereit!");
    return;
  }

  ezb_zcl_on_off_cmd_t cmd = {};

  cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
  cmd.cmd_ctrl.dst_addr.u.short_addr = plugAddress;
  cmd.cmd_ctrl.src_ep = 10;
  cmd.cmd_ctrl.dst_ep = plugEndpoint;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    Serial.println("[PLUG] Zigbee-Lock nicht erhalten!");
    return;
  }

  ezb_err_t result = ezb_zcl_on_off_on_cmd_req(&cmd);

  esp_zigbee_lock_release();

  Serial.printf(
    "[PLUG] Rueckgabe: 0x%04X | Kategorie: %u | Fehlerwert: %u\n",
    (unsigned)result,
    ezb_get_err_category(result),
    ezb_get_err_value(result)
  );

  if (result == EZB_ERR_NONE) {
    plugMessungPlanen();
  }
}

// ==========================================
// STECKDOSE AUSSCHALTEN
// ==========================================

static void plugAusschalten() {

  if (!plugErkannt || plugAddress == 0xFFFF ||
      plugEndpoint == 0) {
    Serial.println("[PLUG] Steckdose noch nicht bereit!");
    return;
  }

  ezb_zcl_on_off_cmd_t cmd = {};

  cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
  cmd.cmd_ctrl.dst_addr.u.short_addr = plugAddress;
  cmd.cmd_ctrl.src_ep = 10;
  cmd.cmd_ctrl.dst_ep = plugEndpoint;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    Serial.println("[PLUG] Zigbee-Lock nicht erhalten!");
    return;
  }

  ezb_err_t result = ezb_zcl_on_off_off_cmd_req(&cmd);

  esp_zigbee_lock_release();

  Serial.printf(
    "[PLUG] Ausschalten Rueckgabe: 0x%04X\n",
    (unsigned)result
  );

  if (result == EZB_ERR_NONE) {
    plugMessungPlanen();
  }
}

// ==========================================
// WIRKLEISTUNG DER STECKDOSE ABFRAGEN
// ==========================================

inline void plugWirkleistungAbfragen() {

  if (!plugBereit || plugAddress == 0xFFFF) {
    Serial.println("[POWER] Steckdose noch nicht bereit.");
    return;
  }
uint16_t attribute[] = {
  0x0505,  // Spannung
  0x0508,  // Strom
  0x050B   // Wirkleistung
};

  ezb_zcl_read_attr_cmd_t req = {};

  req.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
  req.cmd_ctrl.dst_addr.u.short_addr = plugAddress;
  req.cmd_ctrl.dst_ep = plugEndpoint;
  req.cmd_ctrl.src_ep = 10;
  req.cmd_ctrl.cluster_id = 0x0B04;
  req.cmd_ctrl.fc.direction = 0;

  req.payload.attr_number = 3;
  req.payload.attr_field = attribute;

  if (!esp_zigbee_lock_acquire(portMAX_DELAY)) {
    Serial.println("[POWER] Zigbee-Sperre nicht erhalten.");
    return;
  }

  ezb_err_t ret = ezb_zcl_read_attr_cmd_req(&req);

  esp_zigbee_lock_release();

  Serial.printf(
    "[POWER] Abfrage gesendet. Ergebnis: 0x%04X\n",
    ret
  );
}
#endif  // ZIG_PLUG_H

