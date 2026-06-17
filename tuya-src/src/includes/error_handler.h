#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

typedef enum {
    SUCCESS = 0,

    ERROR_NULL_POINTER,
    ERROR_TUYA_INIT,
    ERROR_TUYA_CONNECT,
    ERROR_TUYA_DISCONNECT,
    ERROR_TUYA_DEINIT,

    ERROR_CPU_INFO,
    ERROR_MEMORY_INFO,
    ERROR_UPTIME_INFO,
    ERROR_NETWORK_INFO,

    ERROR_PROPERTY_REPORT,
    ERROR_DAEMON,

    ERROR_UNKNOWN
} ErrorCode;

const char *error_string(ErrorCode error_code);

void print_error(ErrorCode error_code);

#endif