#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "mqtt_client_interface.h"

int send_on_cmd(int pin, const char *port);
int send_off_cmd(int pin, const char *port);
int send_devices_cmd(tuya_mqtt_context_t *context);
int send_get_cmd(int pin, const char *port, const char *model, const char *sensor, tuya_mqtt_context_t *context);

static void devices_cb(struct ubus_request *req, int type, struct blob_attr *msg);
static void get_cb(struct ubus_request *req, int type, struct blob_attr *msg);

#endif