#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include "config.h"
#include "dictionary.h"
#include "program.h"
#include "keys.h"
#include "validkeys.h"
#include "parser.h"
#include "mapper.h"
#include "clock.h"

#define TIMEOUT               20 //(50 times a second)
#define DEVICE_POLL_TIMER     2000 // every two seconds

int main(int argc, char *argv[]) {
    int i, j;
    int max_instance;
    int parse_err;
    int timeout;
    int device_poll_timer;
    int start;
    int stop;
    char *config_file = NULL;
    FILE *fmap = NULL;

    cmdline_config(argc, argv);
    ++argv, --argc;  /* skip over program name */

    for (i=0; i<argc; i++) {
        if (argv[i][0] != '-') {
            config_file = argv[i];
            break;
        }
    }
    if ( config_file != NULL ) {
        fmap = open_file(config_file);
        set_base_directory(config_file);
    } else {
        printf("Reading configuration from stdin\n");
        fmap = stdin;
    }

    if (fmap==NULL) {
        perror("Failed to open map");
        return 1;
    }
    set_mapper_file(fmap);

    program.program=PROGRAM_CODE;
    program.code[0]=HALT;
    parse_err=parse_map();
    if (!parse_err) {
        if (should_daemonize()) {
            kill_running_joymap();
            daemonize();
        } else {
            write_pid_file();
        }
        printf("%d joysticks.\n", njoysticks);
        set_num_joysticks(njoysticks);
        for (i=0; i<njoysticks; i++) {
            set_num_axes(i, joysticks[i].axes);
            set_num_buttons(i, joysticks[i].buttons);
            for (j=0; j<joysticks[i].axes; j++) {
                set_joystick_axis_min(i, j, axes[j].output_min);
                set_joystick_axis_max(i, j, axes[j].output_max);
            }
            printf("joystick%d axes=%d buttons=%d.\n", i, joysticks[i].axes, joysticks[i].buttons);
        }

        register_devices(program.code[0] != HALT);
        /* Create any device instances that are skipped, so that we detect properly */
        for (i=0; i<nbuttons; i++) {
            if (buttons[i].vendor && buttons[i].product) {
                max_instance = max_program_instance(buttons[i].vendor, buttons[i].product);
                if (max_instance > 0) {
                    for (j=0; j<max_instance; j++) {
                        if (!has_program_instance(buttons[i].vendor, buttons[i].product, j)) {
                            remap_empty(buttons[i].vendor, buttons[i].product, j);
                        }
                    }
                }
            }
        }
        for (i=0; i<naxes; i++) {
            if (axes[i].vendor && axes[i].product) {
                max_instance = max_program_instance(axes[i].vendor, axes[i].product);
                if (max_instance > 0) {
                    for (j=0; j<max_instance; j++) {
                        if (!has_program_instance(axes[i].vendor, axes[i].product, j)) {
                            remap_empty(axes[i].vendor, axes[i].product, j);
                        }
                    }
                }
            }
        }
        for (i=0; i<nforces; i++) {
            if (forces[i].vendor && forces[i].product) {
                max_instance = max_program_instance(forces[i].vendor, forces[i].product);
                if (max_instance > 0) {
                    for (j=0; j<max_instance; j++) {
                        if (!has_program_instance(forces[i].vendor, forces[i].product, j)) {
                            remap_empty(forces[i].vendor, forces[i].product, j);
                        }
                    }
                }
            }
        }

        printf("%d button assignments.\n", nbuttons);
        for (i=0; i<nbuttons; i++)
            remap_button(&buttons[i]);
        printf("%d axes assignments.\n", naxes);
        for (i=0; i<naxes; i++)
            remap_axis(&axes[i]);
        printf("%d force feedback assignments.\n", nforces);
        for (i=0; i<nforces; i++)
            remap_ff(&forces[i]);
        for (i=0; i<nscript; i++) {
            set_joystick_number(scriptassign[i].vendor, scriptassign[i].product,
                scriptassign[i].id, scriptassign[i].instance, scriptassign[i].device);
        }
        code_set_program(&program);
    } else {
        printf("Error in map file, nothing done.\n");
        return 1;
    }

    install_event_handlers();
    timeout = TIMEOUT;
    device_poll_timer = DEVICE_POLL_TIMER;
    while (1) {
        start = clock_millis();
        poll_joystick_loop();
        poll_ff();
        stop = clock_millis();
        timeout -= stop - start;
        device_poll_timer -= stop - start;
        /* We silently ignore skipped iterations .... */
        while (timeout <= 0)
            timeout += TIMEOUT;
        if (device_poll_timer <= 0) {
            update_event_handlers();
            install_event_handlers();
        }
        while (device_poll_timer <= 0)
            device_poll_timer += DEVICE_POLL_TIMER;
    }

    mapper_code_uninstall();
    unregister_devices();
    return 0;
}
