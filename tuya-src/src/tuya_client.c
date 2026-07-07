#include <assert.h>
#include <stdio.h>
#include <syslog.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>

#include "tuya_cacert.h"
#include "tuya_log.h"
#include "tuya_error_code.h"
#include "system_interface.h"
#include "mqtt_client_interface.h"
#include "tuyalink_core.h"
#include "cJSON.h"

#include "tuya_client.h"
#include "telemetry.h"

static void on_connected(tuya_mqtt_context_t *context, void *user_data);
static void on_disconnect(tuya_mqtt_context_t *context, void *user_data);
static void on_messages(tuya_mqtt_context_t *context,
                        void *user_data,
                        const tuyalink_message_t *msg);

int tuya_client_start(tuya_mqtt_context_t *client,
                      const char *deviceId,
                      const char *deviceSecret)
{
    int ret = OPRT_OK;

    ret = tuya_mqtt_init(client, &(const tuya_mqtt_config_t) {
        .host = "m1.tuyacn.com",
        .port = 8883,
        .cacert = tuya_cacert_pem,
        .cacert_len = sizeof(tuya_cacert_pem),
        .device_id = deviceId,
        .device_secret = deviceSecret,
        .keepalive = 100,
        .timeout_ms = 2000,
        .on_connected = on_connected,
        .on_disconnect = on_disconnect,
        .on_messages = on_messages
    });

    if (ret != OPRT_OK) {
        return ret;
    }

    ret = tuya_mqtt_connect(client);

    return ret;
}

static void on_connected(tuya_mqtt_context_t *context, void *user_data)
{
    TY_LOGI("on connected");
    syslog(LOG_INFO, "connected to cloud");
}

static void on_disconnect(tuya_mqtt_context_t *context, void *user_data)
{
    TY_LOGI("on disconnect");
    syslog(LOG_INFO, "disconnected from cloud");
}

static void on_messages(tuya_mqtt_context_t *context, void *user_data, const tuyalink_message_t *msg)
{
    switch (msg->type) {
        case THING_TYPE_ACTION_EXECUTE:
            TY_LOGI("ACTION RECEIVED");
            TY_LOGI("DATA: %s", msg->data_string);
            
            if (handle_action(msg->data_string, context) != 0){
                syslog(LOG_ERR, "Action handling failed");
            }
            break;

        default:
            break;
    }

    printf("\r\n");
}

static int turn_on_action(cJSON *pin, cJSON *port)
{
    int ret = send_on_cmd(pin->valueint, port->valuestring);
    if (ret != 0) syslog(LOG_ERR, "Failed to write to ubus");
    syslog(LOG_INFO, "message received from Tuya");
    return ret;
}

static int turn_off_action(cJSON *pin, cJSON *port)
{
    int ret = send_off_cmd(pin->valueint, port->valuestring);
    if (ret != 0) syslog(LOG_ERR, "Failed to write to ubus");
    syslog(LOG_INFO, "message received from Tuya");
    return ret;
}

static int get_method_action(cJSON *port, cJSON *pin, cJSON *model, cJSON *sensor, tuya_mqtt_context_t *context)
{
    int ret = send_get_cmd(pin->valueint, port->valuestring, model->valuestring, sensor->valuestring, context);
    if (ret != 0) syslog(LOG_ERR, "Failed to write to ubus");
    syslog(LOG_INFO, "message received from Tuya");
    return ret;
}

static int handle_turn_on(cJSON *pin, cJSON *port)
{
    if (cJSON_IsNumber(pin) && 
        (cJSON_IsString(port) && (port->valuestring != NULL)) ) {
        return turn_on_action(pin, port);
    } else {
        syslog(LOG_ERR, "Missing or invalid pin or port");
        return -1;
    }
}

static int handle_turn_off(cJSON *pin, cJSON *port)
{
    if (cJSON_IsNumber(pin) && 
        (cJSON_IsString(port) && (port->valuestring != NULL)) ) {
        return turn_off_action(pin, port);
    } else {
        syslog(LOG_ERR, "Missing or invalid pin or port");
        return -1;
    }
}

static int handle_get_devices(tuya_mqtt_context_t *context)
{
    int ret = send_devices_cmd(context);
    if (ret) {
        syslog(LOG_ERR, "Error");
        return -1;
    }
    return 0;
}

static int handle_get_method(cJSON *port, cJSON *pin, cJSON *model, cJSON *sensor, tuya_mqtt_context_t *context)
{
    if (cJSON_IsNumber(pin) && 
        (cJSON_IsString(port) && (port->valuestring != NULL)) &&
        (cJSON_IsString(model) && (model->valuestring != NULL)) &&
        (cJSON_IsString(sensor) && (sensor->valuestring != NULL)) ) {
        return get_method_action(port, pin, model, sensor, context);
    } else {
        syslog(LOG_ERR, "Missing or invalid pin, port, model or sensor");
        return -1;
    }
}

static int handle_action(const char* json_str, tuya_mqtt_context_t *context)
{
    cJSON *json = cJSON_Parse(json_str);

    if (json == NULL) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            printf("Error before: %s\n", error_ptr);
        }
        cJSON_Delete(json);
        return 1;
    }

    cJSON *actionCode = cJSON_GetObjectItem(json, "actionCode");
    if (!cJSON_IsString(actionCode)) {
        syslog(LOG_ERR, "Missing or invalid actionCode");
        cJSON_Delete(json);
        return -1;
    }

    int result = 0;

    if (strcmp(actionCode->valuestring, "turn_on") == 0 ||
        strcmp(actionCode->valuestring, "turn_off") == 0) {
        
        cJSON *inputParams = cJSON_GetObjectItem(json, "inputParams");
        cJSON *pin = cJSON_GetObjectItemCaseSensitive(inputParams, "pin");
        cJSON *port = cJSON_GetObjectItemCaseSensitive(inputParams, "port");

        if (!pin || !port) {
            syslog(LOG_ERR, "Missing pin/port for %s", actionCode->valuestring);
            cJSON_Delete(json);
            return -1;
        }

        result = (strcmp(actionCode->valuestring, "turn_on") == 0)
            ? handle_turn_on(pin, port)
            : handle_turn_off(pin, port);

    } else if (strcmp(actionCode->valuestring, "get_devices") == 0) {
        result = handle_get_devices(context);

    } else if (strcmp(actionCode->valuestring, "get_method") == 0) {
        cJSON *inputParams = cJSON_GetObjectItem(json, "inputParams");
        cJSON *pin = cJSON_GetObjectItemCaseSensitive(inputParams, "pin");
        cJSON *port = cJSON_GetObjectItemCaseSensitive(inputParams, "port");
        cJSON *model = cJSON_GetObjectItemCaseSensitive(inputParams, "model");
        cJSON *sensor = cJSON_GetObjectItemCaseSensitive(inputParams, "sensor");
        if (!pin || !port || !model || !sensor) {
            syslog(LOG_ERR, "Missing pin/port/model/sensor for get_method");
            cJSON_Delete(json);
            return -1;
        }
        result = handle_get_method(port, pin, model, sensor, context);

    } else {
        syslog(LOG_ERR, "Missing or invalid actionCode");
        result = -1;
    }

    cJSON_Delete(json);
    return result;
}

