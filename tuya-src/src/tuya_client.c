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
            
            if (handle_action(msg->data_string) != 0){
                syslog(LOG_ERR, "Action handling failed");
            }
            break;

        default:
            break;
    }

    printf("\r\n");
}

static int write_log_action(cJSON* log_string)
{
    FILE *f = fopen("tmp/tuya_action.log", "a");
    if (f == NULL) {
        if (errno == ENOENT) {
            /* try to create the relative tmp directory and retry */
            if (mkdir("tmp", 0755) == 0) {
                f = fopen("tmp/tuya_action.log", "a");
            } else {
                syslog(LOG_ERR, "Failed to create tmp directory: %s", strerror(errno));
                return -1;
            }
        }
    }

    if (f != NULL) {
        if (fprintf(f, "%s\n", log_string->valuestring) < 0) {
            syslog(LOG_ERR, "Failed to write to tmp/tuya_action.log: %s", strerror(errno));
        } else {
            syslog(LOG_INFO, "Action executed, saved to tmp/tuya_action.log: %s", log_string->valuestring);
        }
        fclose(f);
    } else {
        syslog(LOG_ERR, "Failed to open tmp/tuya_action.log to save action: %s", strerror(errno));
    }
    syslog(LOG_INFO, "message received from Tuya");
    return 0;
}

static int handle_write_log(cJSON *log_string)
{
    if (cJSON_IsString(log_string) && (log_string->valuestring != NULL)) {
        return write_log_action(log_string);
    } else {
        syslog(LOG_ERR, "Missing or invalid log_string");
        return -1;
    }
}

static int handle_action(const char* json_str)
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

    cJSON *inputParams = cJSON_GetObjectItem(json, "inputParams");
    cJSON *log_string = cJSON_GetObjectItemCaseSensitive(inputParams, "log_string");
    cJSON *actionCode = cJSON_GetObjectItem(json, "actionCode");

    if (cJSON_IsString(actionCode) && strcmp(actionCode->valuestring, "write_log")) {
        int result = handle_write_log(log_string);
        cJSON_Delete(json);
        return result;
    } else {
        syslog(LOG_ERR, "Missing or invalid actionCode");
        cJSON_Delete(json);
        return -1;
    }
}

