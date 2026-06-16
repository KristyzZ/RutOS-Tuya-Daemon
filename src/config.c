#include <argp.h>
#include <stdio.h>
#include <stdlib.h>

#include "config.h"

const char *argp_program_version = "Daemon 1.0";

static char doc[] = "Daemon example";
static char args_doc[] = "PRODUCT_ID DEVICE_ID DEVICE_SECRET";

static struct argp_option options[] = {
    {"daemon",       'D', 0,       0, "Program becomes a daemon"},
    {"productId",    'a', "VALUE", 0, "Specify Id of the product"},
    {"deviceId",     'b', "VALUE", 0, "Specify Id of the device"},
    {"deviceSecret", 'c', "VALUE", 0, "Specify Secret of the device"},
    {0}
};

static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
    AppConfig *config = state->input;

    switch (key) {
        case 'a':
            config->productId = arg;
            break;
        case 'b':
            config->deviceId = arg;
            break;
        case 'c':
            config->deviceSecret = arg;
            break;
        case 'D':
            config->daemon = 1;
            break;
        default:
            return ARGP_ERR_UNKNOWN;
    }

    return 0;
}

static struct argp argp = {
    options,
    parse_opt,
    args_doc,
    doc
};

AppConfig parse_arguments(int argc, char **argv)
{
    AppConfig config = {
        .productId = NULL,
        .deviceId = NULL,
        .deviceSecret = NULL,
        .daemon = 0
    };

    argp_parse(&argp, argc, argv, 0, 0, &config);

    if (config.productId == NULL ||
        config.deviceId == NULL ||
        config.deviceSecret == NULL) {
        fprintf(stderr, "Missing required arguments\n");
        argp_help(&argp, stderr, ARGP_HELP_STD_HELP, argv[0]);
        exit(EXIT_FAILURE);
    }

    return config;
}