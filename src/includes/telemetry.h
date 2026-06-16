#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "mqtt_client_interface.h"

int report_system_telemetry(tuya_mqtt_context_t *context);

#endif