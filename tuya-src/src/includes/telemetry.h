#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "mqtt_client_interface.h"

int send_on_cmd(int pin, const char *port);
int send_off_cmd(int pin, const char *port);

#endif