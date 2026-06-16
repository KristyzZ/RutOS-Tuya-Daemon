#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/sysinfo.h>
#include <unistd.h>
#include <math.h>

#include "cJSON.h"
#include "tuya_log.h"
#include "tuya_error_code.h"
#include "system_interface.h"
#include "mqtt_client_interface.h"
#include "tuyalink_core.h"

#include "cpu.h"
#include "ips.h"
#include "become_daemon.h"
#include "config.h"
#include "tuya_client.h"
#include "telemetry.h"
#include "signal_handler.h"
#include "error_handler.h"
#include "logger.h"

int main(int argc, char** argv)
{
    setup_signal_handlers();
    int exit_code = EXIT_SUCCESS;
    int ret = OPRT_OK;

    logger_init();
    syslog(LOG_INFO, "Daemon started");

    AppConfig config = parse_arguments(argc, argv);

    if (config.daemon) {
        int val = become_daemon(0);
        if (val) {
            print_error(ERROR_DAEMON);
            return EXIT_FAILURE;
        }
    }

    tuya_mqtt_context_t client;

    ret = tuya_client_start(&client, config.deviceId, config.deviceSecret);
    if (ret != OPRT_OK) {
        fprintf(stderr, "ERROR: tuya_client_start failed: %d\n", ret);
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }
    syslog(LOG_INFO, "Tuya client started");

    while (!signal_received) {
        ret = tuya_mqtt_loop(&client);
        if (ret != OPRT_OK) {
            fprintf(stderr, "ERROR: tuya_mqtt_loop failed: %d\n", ret);
            exit_code = EXIT_FAILURE;
            goto cleanup;
        }
        
        ret = report_system_telemetry(&client);
        if (ret != OPRT_OK) {
            fprintf(stderr, "ERROR: report_system_telemetry failed: %d\n", ret);
            exit_code = EXIT_FAILURE;
            goto cleanup;
        }
        syslog(LOG_INFO, "Telemetry reported");
    }
    
cleanup:
    signal_info();
    tuya_mqtt_disconnect(&client);
    tuya_mqtt_deinit(&client);
    syslog(LOG_INFO, "Daemon stopped");
    logger_close();

    return ret;
}