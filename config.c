#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "config.h"
#include "mapper.h"

char *current_config[CONFIG_MAX] = {
    /* UINPUT_DEV */
    "/dev/uinput",
    /* EVENT_DEV */
    "/dev/input/event",
    NULL,
};

struct parameter {
    char *name;
    int has_value;
    void (*handler)(void);
};

void set_8bit_calibration(void) {
    set_scale_factor(256, 1, 32767);
}

void set_dynamic_calibration(void) {
    set_dynamic_calibrate(1);
}

void set_background(void) {
    set_daemonize(1);
}

void set_input_calibration(void) {
    set_event_input_calibrate(1);
}

void kill_daemon(void) {
    kill_running_joymap();
    exit(0);
}

struct parameter cmdline_arg[CONFIG_MAX] = {
    /* UINPUT_DEV */
    {"--uinput_dev", 1, NULL},
    /* EVENT_DEV */
    {"--event_dev", 1, NULL},
    {"-c", 0, set_input_calibration},
    {"-d", 0, set_dynamic_calibration},
    {"-8", 0, set_8bit_calibration},
    {"-b", 0, set_background},
    {"-k", 0, kill_daemon},
    {"--daemon", 0, set_background},
    {"--background", 0, set_background},
    {NULL, 0, NULL}
};

char *get_config(int key) {
    if ((key >= CONFIG_MAX) || (key < 0)) {
        fprintf(stderr, "ERR: Invalid config key in code: %d\n", key);
        exit(1);
    }
    return current_config[key];
}

char *set_config(int key, char *value) {
    char *old;
    if ((key >= CONFIG_MAX) || (key < 0)) {
        fprintf(stderr, "ERR: Invalid config key in code: %d\n", key);
        exit(1);
    }
    old = current_config[key];
    current_config[key] = value;
    return old;
}

int match_config(char *arg) {
    int i=0;
    while (cmdline_arg[i].name != NULL) {
        if (strcmp(cmdline_arg[i].name, arg) == 0)
            return i;
        i++;
    }
    return -1;
}

void cmdline_config(int argc, char *argv[]) {
    int i, index;
    for (i=0; i<argc; i++) {
        index = match_config(argv[i]);
        if (index >= 0) {
            if (cmdline_arg[index].has_value) {
                if (i + 1 >= argc) {
                    fprintf(stderr, "Missing argument for: %s\n", argv[i]);
                }
                current_config[index] = argv[++i];
            } else {
                cmdline_arg[index].handler();
            }
        }
    }
}
