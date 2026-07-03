#define _GNU_SOURCE

#include <stdlib.h>
#include <syslog.h>
#include <libubus.h>

#include "become_daemon.h"
#include "signal_handler.h"
#include "logger.h"
#include "error_handler.h"
#include "ubus-methods.h"

int main(void)
{
    setup_signal_handlers();
    logger_init();

    static struct ubus_context *ctx;

    int val = become_daemon(0);
    if (val) {
        print_error(ERROR_DAEMON);
        syslog(LOG_ERR, "Daemon failed to start");
        return EXIT_FAILURE;
    }

    syslog(LOG_INFO, "Daemon started");

    uloop_init();

    syslog(LOG_INFO, "Connecting to ubus...");
    ctx = ubus_connect(NULL);
    if (!ctx) {
        syslog(LOG_ERR, "ubus_connect(NULL) failed");
        return EXIT_FAILURE;
    }
    syslog(LOG_INFO, "Connected");

    ubus_add_uloop(ctx);
    int ret = ubus_add_object(ctx, &esp_object);
    if (ret) {
        syslog(LOG_ERR, "ubus_add_object failed: %s", ubus_strerror(ret));
        return EXIT_FAILURE;
    }
    uloop_run();
    ubus_free(ctx);
    uloop_done();
    syslog(LOG_INFO, "Stopping");

    return EXIT_SUCCESS;
}
