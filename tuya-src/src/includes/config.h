#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    char *productId;
    char *deviceId;
    char *deviceSecret;
    int daemon;
} AppConfig;

AppConfig parse_arguments(int argc, char **argv);

#endif