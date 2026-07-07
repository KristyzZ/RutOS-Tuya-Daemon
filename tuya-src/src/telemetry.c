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