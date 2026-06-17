#ifndef TUYA_CLIENT_H
#define TUYA_CLIENT_H

#include "mqtt_client_interface.h"

int tuya_client_start(tuya_mqtt_context_t *client,
    const char *deviceId,
    const char *deviceSecret);

static int handle_action(const char* json_str);
static int handle_write_log(cJSON *log_string);
static int write_log_action(cJSON* log_string);


#endif