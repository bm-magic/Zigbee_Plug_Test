
#pragma once

/*
  WF_ZTH01-Sensorfunktionen:
  Erkennung, Messwerte, Batterie und Reporting
*/

#define SENSOR_ENDPOINT  1

#define CLUSTER_TEMP     0x0402
#define CLUSTER_HUM      0x0405
#define ATTR_MEASURED    0x0000

#define CLUSTER_POWER        0x0001
#define ATTR_BATTERY_VOLT    0x0020
#define ATTR_BATTERY_PERCENT 0x0021

// IEEE-Adresse des Sensors
static ezb_extaddr_t sensorIeeeAddress = {};

static volatile uint16_t sensorAddress = 0xFFFF;
static uint16_t lastQueriedAddress = 0xFFFF;
static unsigned long lastQuery = 0;
static bool queryPending = false;

// Batterie nach dem ersten Messwert einmalig abfragen
static volatile bool batteryReadPending = false;


/* --------------------------------------------------
   Lesbare Messwertausgabe
   -------------------------------------------------- */


static void printTemperature(int16_t value) {
  zigTempC = value / 100.0f;
  zigTempOk = true;
  zigSensorOk = true;

  int32_t tenths =
      value >= 0 ? (value + 5) / 10 : (value - 5) / 10;

  if (tenths < 0) {
    tenths = -tenths;
    Serial.printf("Temperatur: -%ld,%ld °C\n",
                  (long)(tenths / 10),
                  (long)(tenths % 10));
  } else {
    Serial.printf("Temperatur: %ld,%ld °C\n",
                  (long)(tenths / 10),
                  (long)(tenths % 10));
  }
}


static void printHumidity(uint16_t value) {
  zigHum = value / 100.0f;
  zigHumOk = true;
  zigSensorOk = true;

  uint32_t tenths = (value + 5) / 10;

  Serial.printf("Luftfeuchtigkeit: %lu,%lu %%\n",
                (unsigned long)(tenths / 10),
                (unsigned long)(tenths % 10));
}

static void printBattery(uint8_t value) {
  if (value <= 200) {
    zigBattery = value / 2;
    zigBatteryOk = true;

    Serial.printf("Batterie: %u %%\n",
                  (unsigned)zigBattery);
  }
}


/* --------------------------------------------------
   Bindung eines Sensorclusters an den Coordinator
   -------------------------------------------------- */

static bool bindSensorCluster(
    uint16_t sensorAddress,
    uint16_t cluster
) {
  ezb_zdo_bind_req_t req = {};

  req.dst_nwk_addr = sensorAddress;

  req.field.src_addr = sensorIeeeAddress;
  req.field.src_ep = SENSOR_ENDPOINT;
  req.field.cluster_id = cluster;

  req.field.dst_addr_mode = EZB_ADDR_MODE_EXT;
  req.field.dst_addr.extended_addr = coordinatorIeeeAddress;
  req.field.dst_ep = GATEWAY_ENDPOINT;

  req.cb = bindResponseCallback;
  req.user_ctx = (void *)(uintptr_t)cluster;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    return false;
  }

  ezb_err_t result = ezb_zdo_bind_req(&req);

  esp_zigbee_lock_release();

  return result == EZB_ERR_NONE;
}


/* --------------------------------------------------
   Read Attribute Response und Reporting
   -------------------------------------------------- */

static void zcl_action_handler(
    ezb_zcl_core_action_callback_id_t callback_id,
    void *message
) {

  // Antwort auf Read Attribute
  if (callback_id == EZB_ZCL_CORE_READ_ATTR_RSP_CB_ID) {
    if (!message) return;

    auto *rsp =
        (ezb_zcl_cmd_read_attr_rsp_message_t *)message;

    if (!rsp->in.header) return;

    uint16_t cluster = rsp->in.header->cluster_id;
    auto *var = rsp->in.variables;

    while (var) {
      if (var->status == EZB_ZCL_STATUS_SUCCESS &&
          var->attr_value) {

        if (cluster == CLUSTER_TEMP &&
            var->attr_id == ATTR_MEASURED &&
            var->attr_type == EZB_ZCL_ATTR_TYPE_INT16) {

          int16_t temperature;
          memcpy(&temperature, var->attr_value, sizeof(temperature));

          printTemperature(temperature);
        }

        else if (cluster == CLUSTER_HUM &&
                 var->attr_id == ATTR_MEASURED &&
                 var->attr_type == EZB_ZCL_ATTR_TYPE_UINT16) {

          uint16_t humidity;
          memcpy(&humidity, var->attr_value, sizeof(humidity));

          printHumidity(humidity);
        }

        else if (cluster == CLUSTER_POWER &&
                 var->attr_id == ATTR_BATTERY_PERCENT &&
                 var->attr_type == EZB_ZCL_ATTR_TYPE_UINT8) {

          uint8_t battery;
          memcpy(&battery, var->attr_value, sizeof(battery));

          printBattery(battery);
        }
      }

      var = var->next;
    }
  }

  // Spontane Messwertmeldung des Sensors
  else if (callback_id == EZB_ZCL_CORE_REPORT_ATTR_CB_ID) {
    auto *report =
        (ezb_zcl_cmd_report_attr_message_t *)message;

    if (!report || !report->in.header) return;

    uint16_t cluster = report->in.header->cluster_id;
    auto *var = report->in.variables;

    while (var) {
      if (var->attr_value &&
          var->attr_id == ATTR_MEASURED) {

        if (cluster == CLUSTER_TEMP || cluster == CLUSTER_HUM) {
          if (report->in.header->src_addr.addr_mode ==
              EZB_ADDR_MODE_SHORT) {

            sensorAddress =
                report->in.header->src_addr.u.short_addr;

            batteryReadPending = true;
          }
        }

        if (cluster == CLUSTER_TEMP) {
          int16_t value;
          memcpy(&value, var->attr_value, sizeof(value));

          printTemperature(value);
        }

        if (cluster == CLUSTER_HUM) {
          uint16_t value;
          memcpy(&value, var->attr_value, sizeof(value));

          printHumidity(value);
        }
      }

      var = var->next;
    }
  }
}


/* --------------------------------------------------
   Read Attribute Request
   -------------------------------------------------- */

static void readSensorAttribute(
    uint16_t address,
    uint16_t cluster,
    uint16_t attribute = ATTR_MEASURED
) {
  uint16_t attributeList[1] = { attribute };

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    return;
  }

  ezb_zcl_read_attr_cmd_t cmd = {};

  cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
  cmd.cmd_ctrl.dst_addr.u.short_addr = address;
  cmd.cmd_ctrl.dst_ep = SENSOR_ENDPOINT;
  cmd.cmd_ctrl.src_ep = GATEWAY_ENDPOINT;
  cmd.cmd_ctrl.cluster_id = cluster;

  cmd.cmd_ctrl.fc.manuf_specific = 0;
  cmd.cmd_ctrl.fc.direction = 0;
  cmd.cmd_ctrl.fc.dis_default_rsp = 0;

  cmd.payload.attr_number = 1;
  cmd.payload.attr_field = attributeList;

  ezb_zcl_read_attr_cmd_req(&cmd);

  esp_zigbee_lock_release();
}


/* --------------------------------------------------
   Configure Attribute Reporting
   -------------------------------------------------- */

static bool configureSensorReporting(
    uint16_t address,
    uint16_t cluster
) {
  ezb_zcl_config_report_record_t record = {};

  record.direction = EZB_ZCL_REPORTING_SEND;
  record.attr_id = ATTR_MEASURED;

  if (cluster == CLUSTER_TEMP) {
    record.client.attr_type = EZB_ZCL_ATTR_TYPE_INT16;
    record.client.min_interval = 10;
    record.client.max_interval = 300;
    record.client.reportable_change.s16 = 50;
  }
  else if (cluster == CLUSTER_HUM) {
    record.client.attr_type = EZB_ZCL_ATTR_TYPE_UINT16;
    record.client.min_interval = 10;
    record.client.max_interval = 300;
    record.client.reportable_change.u16 = 100;
  }
  else {
    return false;
  }

  ezb_zcl_config_report_cmd_t cmd = {};

  cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
  cmd.cmd_ctrl.dst_addr.u.short_addr = address;
  cmd.cmd_ctrl.dst_ep = SENSOR_ENDPOINT;
  cmd.cmd_ctrl.src_ep = GATEWAY_ENDPOINT;
  cmd.cmd_ctrl.cluster_id = cluster;

  cmd.payload.record_number = 1;
  cmd.payload.record_field = &record;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    return false;
  }

  ezb_err_t result = ezb_zcl_config_report_cmd_req(&cmd);

  esp_zigbee_lock_release();

  return result == EZB_ERR_NONE;
}


/* --------------------------------------------------
   Read Attribute Reporting Configuration
   -------------------------------------------------- */

static void readSensorReportingConfig(
    uint16_t address,
    uint16_t cluster
) {
  ezb_zcl_read_report_config_record_t record = {};

  record.report_direction = EZB_ZCL_REPORTING_SEND;
  record.attr_id = ATTR_MEASURED;

  ezb_zcl_read_report_config_cmd_t cmd = {};

  cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
  cmd.cmd_ctrl.dst_addr.u.short_addr = address;
  cmd.cmd_ctrl.dst_ep = SENSOR_ENDPOINT;
  cmd.cmd_ctrl.src_ep = GATEWAY_ENDPOINT;
  cmd.cmd_ctrl.cluster_id = cluster;

  cmd.payload.record_number = 1;
  cmd.payload.record_field = &record;

  if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(1000))) {
    return;
  }

  ezb_zcl_read_report_config_cmd_req(&cmd);

  esp_zigbee_lock_release();
}


/* --------------------------------------------------
   Sensor abfragen
   -------------------------------------------------- */

static void querySensor(uint16_t address) {
  readSensorAttribute(address, CLUSTER_TEMP);
  delay(300);

  readSensorAttribute(address, CLUSTER_HUM);
  delay(300);

  readSensorAttribute(
    address,
    CLUSTER_POWER,
    ATTR_BATTERY_PERCENT
  );
}


/* --------------------------------------------------
   Join Handler
   -------------------------------------------------- */

static bool join_tracker_signal_handler(
    const ezb_app_signal_t *signal
) {
  if (!signal) return false;

  if (ezb_app_signal_get_type(signal) ==
      EZB_ZDO_SIGNAL_DEVICE_ANNCE) {

    const ezb_zdo_signal_device_annce_params_t *params =
        (const ezb_zdo_signal_device_annce_params_t *)
        ezb_app_signal_get_params(signal);
if (params) {

  // Zuerst prüfen, ob es unsere Steckdose ist.
  if (zigbeePlugHandleJoin(params)) {
    return false;
  }

  // Andernfalls wie bisher den Sensor behandeln.
  sensorAddress = params->short_addr;
  sensorIeeeAddress = params->device_addr;
}

/*
    if (params) {
      sensorAddress = params->short_addr;
      sensorIeeeAddress = params->device_addr;
    }
*/
  }

  return false;
}

// ---EOF ---12_ZIG_DEV_H
