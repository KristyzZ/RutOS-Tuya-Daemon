#ifndef TUYA_CLIENT_H
#define TUYA_CLIENT_H

#include "mqtt_client_interface.h"

int tuya_client_start(tuya_mqtt_context_t *client,
    const char *deviceId,
    const char *deviceSecret);

static int handle_action(const char* json_str, tuya_mqtt_context_t *context);

static int handle_turn_on(cJSON *pin, cJSON *port);
static int handle_turn_off(cJSON *pin, cJSON *port);
static int handle_get_devices(tuya_mqtt_context_t *context);
static int handle_get_method(cJSON *port, cJSON *pin, cJSON *model, cJSON *sensor, tuya_mqtt_context_t *context);

static int turn_on_action(cJSON *pin, cJSON *port);
static int turn_off_action(cJSON *pin, cJSON *port);
static int get_method_action(cJSON *port, cJSON *pin, cJSON *model, cJSON *sensor, tuya_mqtt_context_t *context);

#endif