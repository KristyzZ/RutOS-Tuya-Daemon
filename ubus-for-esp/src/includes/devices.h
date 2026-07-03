#ifndef DEVICES_H
#define DEVICES_H

#include <libubus.h>

int devices(struct ubus_context *ctx, struct ubus_object *obj,
            struct ubus_request_data *req,
            const char *method, struct blob_attr *msg);

#endif
