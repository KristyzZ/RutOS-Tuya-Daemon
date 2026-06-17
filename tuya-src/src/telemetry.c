#include <stdio.h>
#include <sys/sysinfo.h>
#include <unistd.h>
#include <math.h>
#include <syslog.h>

#include "tuyalink_core.h"

#include "cpu.h"
#include "ips.h"
#include "telemetry.h"
#include "tuya_error_code.h"

int report_system_telemetry(tuya_mqtt_context_t *context)
{
    struct sysinfo info;

    if (sysinfo(&info) != 0) {
        syslog(LOG_ERR, "sysinfo() failed when gathering telemetry");
        return OPRT_COM_ERROR;
    }

    NetworkInfo NetInfo = get_network_interfaces_info();

    unsigned long totalram_mb = info.totalram / 1024 / 1024;
    unsigned long freeram_mb = info.freeram / 1024 / 1024;
    long uptime_min = info.uptime / 60;
    int cpu_val = cpu_usage();
    if (cpu_val < 0) {
        syslog(LOG_WARNING, "cpu_usage() failed, reporting 0%%");
        cpu_val = 0;
    }
    int proc_usage = cpu_val;
    char payload[3072];

    snprintf(payload, sizeof(payload),
            "{"
            "\"total_ram\":%lu,"
            "\"free_ram\":%lu,"
            "\"uptime\":%lu,"
            "\"cpu_usage\":%u,"
            "\"interface_name\":\"%s\","
            "\"ip_address\":\"%s\","
            "\"netmask\":\"%s\","
            "\"tx_amount\":\"%s\","
            "\"rx_amount\":\"%s\","
            "}",
            totalram_mb,
            freeram_mb,
            uptime_min,
            proc_usage,
            NetInfo.interface_name,
            NetInfo.ip,
            NetInfo.netmask,
            NetInfo.tx,
            NetInfo.rx
    );

    tuyalink_thing_property_report(context, NULL, payload);

    /* Log a concise summary to syslog for local diagnostics */
    syslog(LOG_INFO, "telemetry summary: total_ram=%lumb free_ram=%lumb uptime=%ldmin cpu=%d%% iface=%s ip=%s netmask=%s tx=%s rx=%s",
           totalram_mb, freeram_mb, uptime_min, proc_usage,
           NetInfo.interface_name ? NetInfo.interface_name : "",
           NetInfo.ip ? NetInfo.ip : "",
           NetInfo.netmask ? NetInfo.netmask : "",
           NetInfo.tx ? NetInfo.tx : "",
           NetInfo.rx ? NetInfo.rx : "");

    sleep(5);

    return OPRT_OK;
}