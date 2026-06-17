#include <stdio.h>
#include "error_handler.h"

const char *error_string(ErrorCode error_code)
{
    switch (error_code) {

        case SUCCESS:
            return "Success";

        case ERROR_NULL_POINTER:
            return "Null pointer error";

        case ERROR_TUYA_INIT:
            return "Failed to initialize Tuya MQTT";

        case ERROR_TUYA_CONNECT:
            return "Failed to connect to Tuya cloud";

        case ERROR_TUYA_DISCONNECT:
            return "Failed to disconnect from Tuya cloud";

        case ERROR_TUYA_DEINIT:
            return "Failed to deinitialize Tuya MQTT";

        case ERROR_CPU_INFO:
            return "Failed to retrieve CPU information";

        case ERROR_MEMORY_INFO:
            return "Failed to retrieve memory information";

        case ERROR_UPTIME_INFO:
            return "Failed to retrieve uptime information";

        case ERROR_NETWORK_INFO:
            return "Failed to retrieve network information";

        case ERROR_PROPERTY_REPORT:
            return "Failed to report property to Tuya cloud";

        case ERROR_DAEMON:
            return "Failed to make program a Daemon";

        case ERROR_UNKNOWN:
        default:
            return "Unknown error";
    }
}

void print_error(ErrorCode error_code)
{
    fprintf(stderr, "ERROR: %s\n", error_string(error_code));
}