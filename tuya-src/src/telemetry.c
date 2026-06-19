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

static void system_cb(struct ubus_request *req, int type, struct blob_attr *msg);
static void network_cb(struct ubus_request *req, int type, struct blob_attr *msg);

int rc = 0;

struct SystemData {
	int total;
	int free;
    int uptime;
	char address[32];
	int mask;
};

enum {
	TOTAL_MEMORY,
	FREE_MEMORY,
	__MEMORY_MAX,
};

enum {
	IP_ADDRESS,
	NETMASK,
	__NETWORK_MAX,
};

enum {
    NET_IPV4,
    __NET_MAX,
};

enum {
	MEMORY_DATA,
    UPTIME,
	NETWORK_DATA,
	__INFO_MAX,
};

static const struct blobmsg_policy memory_policy[__MEMORY_MAX] = {
	[TOTAL_MEMORY]	= { .name = "total", .type = BLOBMSG_TYPE_INT64 },
	[FREE_MEMORY]	= { .name = "free", .type = BLOBMSG_TYPE_INT64 },
};

static const struct blobmsg_policy network_policy[__NETWORK_MAX] = {
	[IP_ADDRESS]	= { .name = "address", .type = BLOBMSG_TYPE_STRING },
	[NETMASK]		= { .name = "mask", .type = BLOBMSG_TYPE_INT32 },
};

static const struct blobmsg_policy info_policy[__INFO_MAX] = {
	[MEMORY_DATA]	= { .name = "memory", .type = BLOBMSG_TYPE_TABLE },
    [UPTIME]		= { .name = "uptime", .type = BLOBMSG_TYPE_INT32 },
	[NETWORK_DATA]	= { .name = "ipv4-address", .type = BLOBMSG_TYPE_ARRAY },
};

static const struct blobmsg_policy net_status_policy[__NET_MAX] = {
    [NET_IPV4] = { .name = "ipv4-address", .type = BLOBMSG_TYPE_ARRAY },
};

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
	    ubus_invoke(ctx, id, "info", NULL, system_cb, &memory, 3000)) {
		fprintf(stderr, "cannot request memory info from procd\n");
		rc = -1;
	}

    struct uci_context *cursor;
    struct uci_package *config;
    struct uci_element *e;
    struct uci_section *section;

    cursor = uci_alloc_context();
    rc = uci_load(cursor, "network", &config);
    if (rc != UCI_OK) {
        uci_perror(cursor, "UCI ");
        goto clean_up;
    }

	char names[256] = "";
	char ip_address[256] = "";
	char netmask[256] = "";

	uci_foreach_element(&config->sections, e) {
		section = uci_to_section(e);
		char dest[64] = "network.interface.";
		if (strcmp(section->type, "interface") == 0) {
			if (strcmp(section->e.name, "loopback") == 0) continue;
			strcat(dest, section->e.name);
			strcat(names, section->e.name);
			strcat(names, "\n");

			memset(memory.address, 0, sizeof(memory.address));  // ← add here
			memory.mask = 0;                                     // ← add here
			if (ubus_lookup_id(ctx, dest, &id) ||
				ubus_invoke(ctx, id, "status", NULL, network_cb, &memory, 3000)) {
				fprintf(stderr, "cannot request network info from procd\n");
				rc = -1;
			}

			strcat(ip_address, memory.address);
			strcat(ip_address, "\n");
			char tmp[16];
			snprintf(tmp, sizeof(tmp), "%d", memory.mask);
			strcat(netmask, tmp);
			strcat(netmask, "\n");
		}
	}

    long int totalram_mb = memory.total / 1024 / 1024;
    long int freeram_mb = memory.free / 1024 / 1024;
    long int uptime_min = memory.uptime / 60;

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
            "\"cpu_usage\":%u,"
            "\"interface_name\":\"%s\","
            "\"ip_address\":\"%s\","
            "\"netmask\":\"%s\""
            "}",
            totalram_mb,
            freeram_mb,
            uptime_min,
            proc_usage,
			names,
			ip_address,
			netmask
    );

    tuyalink_thing_property_report(context, NULL, payload);

    syslog(LOG_INFO, "telemetry summary: total_ram=%lumb free_ram=%lumb uptime=%ldmin cpu=%d%%",
           totalram_mb, freeram_mb, uptime_min, proc_usage);

    sleep(5);

	clean_up:
        uci_free_context(cursor);
		ubus_free(ctx);

    return OPRT_OK;
}

static void system_cb(struct ubus_request *req, int type, struct blob_attr *msg)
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

    if (!tb[UPTIME]) {
		fprintf(stderr, "No uptime data received\n");
		rc = -1;
		return;
	}

	blobmsg_parse(memory_policy, __MEMORY_MAX, memory, blobmsg_data(tb[MEMORY_DATA]),
	blobmsg_data_len(tb[MEMORY_DATA]));

	sysData->total  = blobmsg_get_u64(memory[TOTAL_MEMORY]);
	sysData->free   = blobmsg_get_u64(memory[FREE_MEMORY]);
    sysData->uptime = blobmsg_get_u32(tb[UPTIME]);
}

static void network_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
    struct SystemData *sysData = (struct SystemData *)req->priv;
	struct blob_attr *tb[__NET_MAX];
	struct blob_attr *network[__NETWORK_MAX];

	blobmsg_parse(net_status_policy, __NET_MAX, tb, blob_data(msg), blob_len(msg));
	
	if (!tb[NET_IPV4]) {
		fprintf(stderr, "No network data received\n");
		rc = -1;
		return;
	}

	struct blob_attr *cur;
	int rem;
	blobmsg_for_each_attr(cur, tb[NET_IPV4], rem) {
		blobmsg_parse(network_policy, __NETWORK_MAX, network,
					blobmsg_data(cur), blobmsg_len(cur));
		strncpy(sysData->address, blobmsg_get_string(network[IP_ADDRESS]),
				sizeof(sysData->address) - 1);
		sysData->mask = blobmsg_get_u32(network[NETMASK]);
		break;
	}
}