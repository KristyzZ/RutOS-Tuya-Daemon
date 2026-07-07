#include <stdio.h>
#include <sys/sysinfo.h>
#include <unistd.h>
#include <math.h>
#include <syslog.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <uci.h>
#include <stdlib.h>

#include "tuyalink_core.h"

#include "cpu.h"
#include "ips.h"
#include "telemetry.h"
#include "tuya_error_code.h"
#include "cJSON.h"

struct devices_result {
    cJSON *devices_array;
};

int send_on_cmd(int pin, const char *port)
{
	struct ubus_context *ctx;
	uint32_t id;

	int rc = 0;

	struct blob_buf req = {0};
	blob_buf_init(&req, 0);

	blobmsg_add_u32(&req, "pin", pin);
	blobmsg_add_string(&req, "port", port);

	ctx = ubus_connect(NULL);
	if (!ctx) {
		syslog(LOG_ERR, "Failed to connect to ubus");
		rc = -1;
		goto clean_up;
	}

	syslog(LOG_INFO, "Received pin=%d port=%s, sending 'on' to esp.controller", pin, port);
	if (ubus_lookup_id(ctx, "esp.controller", &id) ||
		ubus_invoke(ctx, id, "on", req.head, NULL, NULL, 3000)) {
		syslog(LOG_ERR, "cannot request memory info from procd");
		rc = -1;
	}

clean_up:
	blob_buf_free(&req);
	if (ctx) ubus_free(ctx);
	return rc;
}

int send_off_cmd(int pin, const char *port)
{
	struct ubus_context *ctx;
	uint32_t id;

	int rc = 0;

	struct blob_buf req = {0};
	blob_buf_init(&req, 0);

	blobmsg_add_u32(&req, "pin", pin);
	blobmsg_add_string(&req, "port", port);

	ctx = ubus_connect(NULL);
	if (!ctx) {
		syslog(LOG_ERR, "Failed to connect to ubus");
		rc = -1;
		goto clean_up;
	}

	syslog(LOG_INFO, "Received pin=%d port=%s, sending 'off' to esp.controller", pin, port);
	if (ubus_lookup_id(ctx, "esp.controller", &id) ||
		ubus_invoke(ctx, id, "off", req.head, NULL, NULL, 3000)) {
		syslog(LOG_ERR, "cannot request memory info from procd");
		rc = -1;
	}

clean_up:
	blob_buf_free(&req);
	if (ctx) ubus_free(ctx);
	return rc;
}

int send_devices_cmd(tuya_mqtt_context_t *context)
{
	struct ubus_context *ctx;
	uint32_t id;

	int rc = 0;

	ctx = ubus_connect(NULL);
	if (!ctx) {
		syslog(LOG_ERR, "Failed to connect to ubus");
		rc = -1;
		goto clean_up;
	}

	struct devices_result result = {0};

	syslog(LOG_INFO, "Getting 'devices' from esp.controller");
	if (ubus_lookup_id(ctx, "esp.controller", &id) ||
		ubus_invoke(ctx, id, "devices", NULL, devices_cb, &result, 3000)) {
		syslog(LOG_ERR, "cannot request memory info from procd");
		rc = -1;
		goto clean_up;
	}

	if (!result.devices_array) {
		syslog(LOG_ERR, "devices_array is NULL after ubus_invoke");
		rc = -1;
		goto clean_up;
	}

	char *devices_str = cJSON_PrintUnformatted(result.devices_array);
	cJSON_Delete(result.devices_array);

	if (!devices_str) {
		syslog(LOG_ERR, "Failed to serialize devices array");
		rc = -1;
		goto clean_up;
	}

	cJSON *payload_obj = cJSON_CreateObject();
	cJSON_AddItemToObject(payload_obj, "devices", cJSON_CreateString(devices_str));

	char *payload_str = cJSON_PrintUnformatted(payload_obj);
	cJSON_Delete(payload_obj);
	free(devices_str);

	if (!payload_str) {
		syslog(LOG_ERR, "Failed to serialize payload");
		rc = -1;
		goto clean_up;
	}

	int publish_ret = tuyalink_thing_property_report(context, NULL, payload_str);
	free(payload_str);

	ubus_free(ctx);
	return publish_ret;

clean_up:
	if (ctx) ubus_free(ctx);
	return rc;
}

static void devices_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
	struct devices_result *result = req->priv;

	if (!msg) return;

	enum {
	PORTS_LIST,
	__PORTS_MAX
	};

	static const struct blobmsg_policy policy[__PORTS_MAX] = {
    		[PORTS_LIST] = { .name = "ports", .type = BLOBMSG_TYPE_ARRAY },
	};

	struct blob_attr *tb[__PORTS_MAX];
	int ret = blobmsg_parse(policy, __PORTS_MAX, tb, blob_data(msg), blob_len(msg));
	if (ret) {
		syslog(LOG_ERR, "Parsing failed");
		return;
	}

	result->devices_array = cJSON_CreateArray();
	struct blob_attr *cur;
	int rem;

	blobmsg_for_each_attr(cur, tb[PORTS_LIST], rem) {

		enum {
			PORT_NAME,
			PORT_VID,
			PORT_PID,
			__PORT_MAX
		};

		static const struct blobmsg_policy port_policy[__PORT_MAX] = {
			[PORT_NAME] = { .name = "port", .type = BLOBMSG_TYPE_STRING },
			[PORT_VID] = { .name = "VID", .type = BLOBMSG_TYPE_INT32 },
			[PORT_PID] = { .name = "PID", .type = BLOBMSG_TYPE_INT32 },
		};

		struct blob_attr *port_tb[__PORT_MAX];
		int ret = blobmsg_parse(port_policy, __PORT_MAX, port_tb, blobmsg_data(cur), blobmsg_data_len(cur));
		if (ret) {
			syslog(LOG_ERR, "Parsing failed");
			return;
		}

		cJSON *device = cJSON_CreateObject();

		if (port_tb[PORT_NAME])
            		cJSON_AddStringToObject(device, "port", blobmsg_get_string(port_tb[PORT_NAME]));
        	if (port_tb[PORT_VID])
            		cJSON_AddNumberToObject(device, "VID", blobmsg_get_u32(port_tb[PORT_VID]));
        	if (port_tb[PORT_PID])
            		cJSON_AddNumberToObject(device, "PID", blobmsg_get_u32(port_tb[PORT_PID]));

        	cJSON_AddItemToArray(result->devices_array, device);
	}
}