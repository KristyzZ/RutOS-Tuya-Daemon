#include <stdio.h>
#include <sys/sysinfo.h>
#include <unistd.h>
#include <math.h>
#include <syslog.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>

#include "tuyalink_core.h"

#include "cpu.h"
#include "ips.h"
#include "telemetry.h"
#include "tuya_error_code.h"

int rc = 0;

struct SystemData {
	int total;
	int free;
    int uptime;
};

enum {
	TOTAL_MEMORY,
	FREE_MEMORY,
	__MEMORY_MAX,
};

enum {
	MEMORY_DATA,
    UPTIME,
	__INFO_MAX,
};

static const struct blobmsg_policy memory_policy[__MEMORY_MAX] = {
	[TOTAL_MEMORY]	  = { .name = "total", .type = BLOBMSG_TYPE_INT64 },
	[FREE_MEMORY]	  = { .name = "free", .type = BLOBMSG_TYPE_INT64 },
};

static const struct blobmsg_policy info_policy[__INFO_MAX] = {
	[MEMORY_DATA] = { .name = "memory", .type = BLOBMSG_TYPE_TABLE },
    [UPTIME] = { .name = "uptime", .type = BLOBMSG_TYPE_INT32 },
};

static void board_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
	struct SystemData *sysData = (struct SystemData *)req->priv;
	struct blob_attr *tb[__INFO_MAX];
	struct blob_attr *memory[__MEMORY_MAX];

	blobmsg_parse(info_policy, __INFO_MAX, tb, blob_data(msg), blob_len(msg));

	if (!tb[MEMORY_DATA]) {
		fprintf(stderr, "No memory data received\n");
		rc = -1;
		return;
	}

	fprintf(stderr, "MEMORY PASSED\n"); // debugging, delete later

    if (!tb[UPTIME]) {
		fprintf(stderr, "No uptime data received\n");
		rc = -1;
		return;
	}

	fprintf(stderr, "UPTIME PASSED\n"); // debugging, delete later

	blobmsg_parse(memory_policy, __MEMORY_MAX, memory, blobmsg_data(tb[MEMORY_DATA]),
		        blobmsg_data_len(tb[MEMORY_DATA]));

	sysData->total  = blobmsg_get_u64(memory[TOTAL_MEMORY]);
	sysData->free   = blobmsg_get_u64(memory[FREE_MEMORY]);
    sysData->uptime = blobmsg_get_u32(tb[UPTIME]);
}

int report_system_telemetry(tuya_mqtt_context_t *context)
{
    struct ubus_context *ctx;
	uint32_t id;

	struct SystemData memory = { 0 };

	ctx = ubus_connect(NULL);
	if (!ctx) {
		fprintf(stderr, "Failed to connect to ubus\n");
		return -1;
	}

	if (ubus_lookup_id(ctx, "system", &id) ||
	    ubus_invoke(ctx, id, "info", NULL, board_cb, &memory, 3000)) {
		fprintf(stderr, "cannot request memory info from procd\n");
		rc = -1;
	}

    long int totalram_mb = memory.total / 1024 / 1024;
    long int freeram_mb = memory.free / 1024 / 1024;
    long int uptime_min = memory.uptime / 60;

	ubus_free(ctx);
    
    int cpu_val = cpu_usage();
    if (cpu_val < 0) {
        syslog(LOG_WARNING, "cpu_usage() failed, reporting 0%%");
        cpu_val = 0;
    }
    int proc_usage = cpu_val;
    char payload[3072];
       
    snprintf(payload, sizeof(payload),
            "{"
            "\"total_ram\":%ld,"
            "\"free_ram\":%ld,"
            "\"uptime\":%ld,"
            "\"cpu_usage\":%u"
            "}",
            totalram_mb,
            freeram_mb,
            uptime_min,
            proc_usage
    );

    tuyalink_thing_property_report(context, NULL, payload);

    syslog(LOG_INFO, "telemetry summary: total_ram=%lumb free_ram=%lumb uptime=%ldmin cpu=%d%%",
           totalram_mb, freeram_mb, uptime_min, proc_usage);

    sleep(5);

    return OPRT_OK;
}
