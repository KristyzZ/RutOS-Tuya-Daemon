#define _GNU_SOURCE

#include <syslog.h>
#include <libserialport.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>

#include "devices.h"

int devices(struct ubus_context *ctx, struct ubus_object *obj,
            struct ubus_request_data *req,
            const char *method, struct blob_attr *msg)
{
    struct sp_port **port_list;

    syslog(LOG_INFO, "Getting port list");

    enum sp_return result = sp_list_ports(&port_list);
    if (result != SP_OK) {
        syslog(LOG_ERR, "sp_list_ports() failed!");
        return UBUS_STATUS_UNKNOWN_ERROR;
    }

    struct blob_buf buf_port = {0};
	blob_buf_init(&buf_port, 0);

    void *array = blobmsg_open_array(&buf_port, "ports");
    int i;

    for (i = 0; port_list[i] != NULL; i++) {
        struct sp_port *port = port_list[i];

        char *port_name = sp_get_port_name(port);
        if (!port_name) continue;
        syslog(LOG_INFO, "Found port: %s", port_name);

        int usb_vid, usb_pid;
        enum sp_return vid_pid_result = sp_get_port_usb_vid_pid(port, &usb_vid, &usb_pid);
        if (vid_pid_result != SP_OK) {
            syslog(LOG_ERR, "sp_get_port_usb_vid_pid failed for %s", port_name);
            continue;
        }

        void *table = blobmsg_open_table(&buf_port, NULL);

        blobmsg_add_string(&buf_port, "port", port_name);
        blobmsg_add_u32(&buf_port, "VID", usb_vid);
        blobmsg_add_u32(&buf_port, "PID", usb_pid);

        blobmsg_close_table(&buf_port, table);
    }
    blobmsg_close_array(&buf_port, array);

    syslog(LOG_INFO, "Found %d ports.", i);


	ubus_send_reply(ctx, req, buf_port.head);
	blob_buf_free(&buf_port);

    syslog(LOG_INFO, "Freeing port list.");

    sp_free_port_list(port_list);

    return 0;
}
