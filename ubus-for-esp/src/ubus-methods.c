#define _GNU_SOURCE

#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <syslog.h>
#include <libserialport.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>

#include "devices.h"
#include "ubus-methods.h"

static int on_method(struct ubus_context *ctx, struct ubus_object *obj,
                      struct ubus_request_data *req,
                      const char *method, struct blob_attr *msg);

static int get_method(struct ubus_context *ctx, struct ubus_object *obj,
                      struct ubus_request_data *req,
                      const char *method, struct blob_attr *msg);

static int off_method(struct ubus_context *ctx, struct ubus_object *obj,
                      struct ubus_request_data *req,
                      const char *method, struct blob_attr *msg);

enum {
	PIN_NAME,
    PORT_NAME,
	__ON_MAX
};

enum {
    GET_PORT,
    GET_PIN,
    GET_MODEL,
    GET_SENSOR,
    __GET_MAX
};

static const struct blobmsg_policy on_off_policy[__ON_MAX] = {
	[PIN_NAME]  = { .name = "pin", .type = BLOBMSG_TYPE_INT32 },
    [PORT_NAME] = { .name = "port", .type = BLOBMSG_TYPE_STRING },
};

static const struct blobmsg_policy get_policy[__GET_MAX] = {
    [GET_PORT]   = { .name = "port",   .type = BLOBMSG_TYPE_STRING },
    [GET_PIN]    = { .name = "pin",    .type = BLOBMSG_TYPE_INT32 },
    [GET_MODEL]  = { .name = "model",  .type = BLOBMSG_TYPE_STRING },
    [GET_SENSOR] = { .name = "sensor", .type = BLOBMSG_TYPE_STRING },
};

static const struct ubus_method esp_methods[] = {
    UBUS_METHOD_NOARG("devices", devices),
    UBUS_METHOD("on", on_method, on_off_policy),
    UBUS_METHOD("off", off_method, on_off_policy),
    UBUS_METHOD("get", get_method, get_policy),
};

static struct ubus_object_type esp_object_type =
    UBUS_OBJECT_TYPE("esp.controller", esp_methods);

struct ubus_object esp_object = {
    .name = "esp.controller",
    .type = &esp_object_type,
    .methods = esp_methods,
    .n_methods = ARRAY_SIZE(esp_methods),
};

static int on_method(struct ubus_context *ctx, struct ubus_object *obj,
                    struct ubus_request_data *req,
                      const char *method, struct blob_attr *msg)
{
    struct blob_attr *tb[__ON_MAX];
    int ret = blobmsg_parse(on_off_policy, __ON_MAX, tb, blob_data(msg), blob_len(msg));
    if (ret) {
        syslog(LOG_ERR, "Parsing failed");
        return -1;
    }

    if (!tb[PORT_NAME] || !tb[PIN_NAME])
        return UBUS_STATUS_INVALID_ARGUMENT;

    const char *req_port = blobmsg_get_string(tb[PORT_NAME]);
    uint32_t req_pin = blobmsg_get_u32(tb[PIN_NAME]);

    struct blob_buf buf = {0};
	blob_buf_init(&buf, 0);

    blobmsg_add_string(&buf, "port", req_port);
    blobmsg_add_u32(&buf, "pin", req_pin);

    struct sp_port *target = NULL;
    enum sp_return result = sp_get_port_by_name(req_port, &target);
    if (result != SP_OK) {
        syslog(LOG_ERR, "Non-existent port: %s!", req_port);
        ret = UBUS_STATUS_INVALID_ARGUMENT;
        goto cleanup;
    }

    syslog(LOG_INFO, "Opening port %s", req_port);

    sp_open(target, SP_MODE_READ_WRITE);
    sp_set_baudrate(target, 9600);
    syslog(LOG_INFO, "Sending reply to: %s", req_port);

    char cmd[64];
    snprintf(cmd, sizeof(cmd), "{\"action\": \"on\", \"pin\": %u}", req_pin);
    result = sp_blocking_write(target, cmd, strlen(cmd), 1000);
    if (result < 0) {
        syslog(LOG_ERR, "Failed to write to %s!", req_port);
        ret = UBUS_STATUS_UNKNOWN_ERROR;
        goto cleanup;
    }

    ubus_send_reply(ctx, req, buf.head);
    ret = UBUS_STATUS_OK;
cleanup:
    sp_close(target);
	blob_buf_free(&buf);

    return ret;
}

static int off_method(struct ubus_context *ctx, struct ubus_object *obj,
                      struct ubus_request_data *req,
                      const char *method, struct blob_attr *msg)
{
    struct blob_attr *tb[__ON_MAX];
    int ret = blobmsg_parse(on_off_policy, __ON_MAX, tb, blob_data(msg), blob_len(msg));
    if (ret) {
        syslog(LOG_ERR, "Parsing failed");
        return -1;
    }

    if (!tb[PORT_NAME] || !tb[PIN_NAME])
        return UBUS_STATUS_INVALID_ARGUMENT;

    const char *req_port = blobmsg_get_string(tb[PORT_NAME]);
    uint32_t req_pin = blobmsg_get_u32(tb[PIN_NAME]);

    struct blob_buf buf = {0};

	blob_buf_init(&buf, 0);

    blobmsg_add_string(&buf, "port", req_port);
    blobmsg_add_u32(&buf, "pin", req_pin);

    struct sp_port *target = NULL;
    enum sp_return result = sp_get_port_by_name(req_port, &target);
    if (result != SP_OK) {
        syslog(LOG_ERR, "Non-existent port: %s!", req_port);
        ret = UBUS_STATUS_INVALID_ARGUMENT;
        goto cleanup;
    }

    syslog(LOG_INFO, "Opening port %s", req_port);

    sp_open(target, SP_MODE_READ_WRITE);
    sp_set_baudrate(target, 9600);
    syslog(LOG_INFO, "Sending reply to: %s", req_port);

    char cmd[64];
    snprintf(cmd, sizeof(cmd), "{\"action\": \"off\", \"pin\": %u}", req_pin);
    result = sp_blocking_write(target, cmd, strlen(cmd), 1000);
    if (result < 0) {
        syslog(LOG_ERR, "Failed to write to %s!", req_port);
        ret = UBUS_STATUS_UNKNOWN_ERROR;
        goto cleanup;
    }

    ubus_send_reply(ctx, req, buf.head);
    ret = UBUS_STATUS_OK;

cleanup:
    sp_close(target);
	blob_buf_free(&buf);

    return ret;
}

static int get_method(struct ubus_context *ctx, struct ubus_object *obj,
                      struct ubus_request_data *req,
                      const char *method, struct blob_attr *msg)
{
    struct blob_attr *tb[__GET_MAX];
    int ret = blobmsg_parse(get_policy, __GET_MAX, tb, blob_data(msg), blob_len(msg));
    if (ret) {
        syslog(LOG_ERR, "Parsing failed");
        return UBUS_STATUS_INVALID_ARGUMENT;
    }

    if (!tb[GET_PORT] || !tb[GET_PIN] || !tb[GET_MODEL] || !tb[GET_SENSOR])
        return UBUS_STATUS_INVALID_ARGUMENT;

    const char *req_port   = blobmsg_get_string(tb[GET_PORT]);
    uint32_t req_pin       = blobmsg_get_u32(tb[GET_PIN]);
    const char *req_model  = blobmsg_get_string(tb[GET_MODEL]);
    const char *req_sensor = blobmsg_get_string(tb[GET_SENSOR]);

    struct blob_buf buf = {0};
    blob_buf_init(&buf, 0);

    struct sp_port *target = NULL;
    enum sp_return result = sp_get_port_by_name(req_port, &target);
    if (result != SP_OK) {
        syslog(LOG_ERR, "Non-existent port: %s!", req_port);
        ret = UBUS_STATUS_INVALID_ARGUMENT;
        goto cleanup;
    }

    syslog(LOG_INFO, "Opening port %s", req_port);

    if (sp_open(target, SP_MODE_READ_WRITE) != SP_OK) {
        syslog(LOG_ERR, "Failed to open %s", req_port);
        ret = UBUS_STATUS_UNKNOWN_ERROR;
        goto cleanup_free;
    }
    sp_set_baudrate(target, 9600);

    char cmd[512];
    snprintf(cmd, sizeof(cmd),
             "{\"action\": \"get\", \"sensor\": \"%s\", \"pin\": %u, \"model\": \"%s\"}\n",
             req_sensor, req_pin, req_model);

    result = sp_blocking_write(target, cmd, strlen(cmd), 1000);
    if (result < 0) {
        syslog(LOG_ERR, "Failed to write to %s!", req_port);
        ret = UBUS_STATUS_UNKNOWN_ERROR;
        goto cleanup_close;
    }
    syslog(LOG_INFO, "Sent to %s: %s", req_port, cmd);
    syslog(LOG_INFO, "Wrote %d of %zu bytes", result, strlen(cmd));

    char receive[512] = {0};
    result = sp_blocking_read(target, receive, sizeof(receive) - 1, 3000);
    if (result < 0) {
        syslog(LOG_ERR, "Failed to read from %s!", req_port);
        ret = UBUS_STATUS_UNKNOWN_ERROR;
        goto cleanup_close;
    }
    receive[result] = '\0';
    syslog(LOG_INFO, "Received from %s: %s", req_port, receive);
    syslog(LOG_INFO, "Read %d bytes: '%s'", result, receive);

    if (!blobmsg_add_json_from_string(&buf, receive)) {
        syslog(LOG_ERR, "Failed to parse ESP JSON response: %s", receive);
        ret = UBUS_STATUS_UNKNOWN_ERROR;
        goto cleanup_close;
    }
    ret = UBUS_STATUS_OK;

cleanup_close:
    sp_close(target);
cleanup_free:
    sp_free_port(target);
cleanup:
    ubus_send_reply(ctx, req, buf.head);
    blob_buf_free(&buf);

    return ret;
}
