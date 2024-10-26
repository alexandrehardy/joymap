#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#ifndef ULONG_BITS
#define ULONG_BITS (8 * sizeof (unsigned long))
#endif

int has_bit(unsigned long data[], const size_t bit) {
    return !!(data[bit / ULONG_BITS] & (1uL << (bit % ULONG_BITS)));
}

void print_data(int aval[], int bval[], int axes, int btns, unsigned long absbits[], unsigned long keybits[]) {
    int i;
    for (i=0; i<btns; i++) {
        if (has_bit(keybits, i+BTN_JOYSTICK)) {
            printf("%3d |", bval[i]);
        }
    }
    for (i=0; i<axes; i++) {
        if (has_bit(absbits, i)) {
            printf(" %5d |", aval[i]);
        }
    }
    printf("    \r");
    fflush(stdout);
}

void print_data_hdr(int aval[], int bval[], int axes, int btns, int btn_count, unsigned long absbits[], unsigned long keybits[]) {
    int i;
    printf("js0: axes=%d, buttons=%d\n", axes, btn_count);
    for (i=0; i<btns; i++) {
        if (has_bit(keybits, i+BTN_JOYSTICK)) {
            printf("b%03d|", i);
        }
    }
    for (i=0; i<axes; i++) {
        if (has_bit(absbits, i)) {
            printf("  a%02d  |", i, aval[i]);
        }
    }
    printf("\n");
    for (i=0; i<btns; i++) {
        if (has_bit(keybits, i+BTN_JOYSTICK)) {
            printf("_____");
        }
    }
    for (i=0; i<axes; i++) {
        if (has_bit(absbits, i)) {
            printf("________");
        }
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    int fd,i,r;
    int aval[2048];
    int bval[2048];
    unsigned int axes, btns;
    int btn_count = 0;
    struct input_id id;
    char devname[256];
    struct input_event ev;
    unsigned long absbits[1 + ABS_MAX / ULONG_BITS] = { 0 };
    unsigned long keybits[1 + KEY_MAX / ULONG_BITS] = { 0 };

    if (argc>=2)
        fd=open(argv[1], O_RDONLY|O_NONBLOCK);
    else {
        printf("Usage: input_info /dev/input/event0 (choose suitable device)\n");
        return 1;
    }
    if (fd<0) {    
        perror("Failed to open device");
        return 1;
    }
    r = ioctl(fd, EVIOCGID, &id);
    if (r < 0) {
        perror("Failed to get vendor and product id");
        return 1;
    }
    memset(devname, 0, 256);
    r = ioctl(fd, EVIOCGNAME(255), devname);
    if (r < 0) {
        perror("Failed to get input device name");
        return 1;
    }
    r = ioctl(fd, EVIOCGBIT(EV_ABS, ABS_MAX+1), &absbits);
    if (r < 0) {
        perror("Failed to get input device axes");
        return 1;
    }
    r = ioctl(fd, EVIOCGBIT(EV_KEY, KEY_MAX+1), &keybits);
    if (r < 0) {
        perror("Failed to get input device buttons");
        return 1;
    }
    fprintf(stderr, "Found device %s (vendor=0x%04x, product=0x%04x)\n", devname, id.vendor, id.product);
    axes = 0;
    btns = 0;
    btn_count = 0;
    for (i=0; i<ABS_MAX; i++) {
        if (has_bit(absbits, i)) {
            axes = i + 1;
        }
    }
    for (i=BTN_JOYSTICK; i<KEY_MAX; i++) {
        if (has_bit(keybits, i)) {
            btns = i + 1 - BTN_JOYSTICK;
            btn_count++;
        }
    }

    memset(aval, 0, sizeof(aval));
    memset(bval, 0, sizeof(bval));
    print_data_hdr(aval, bval, axes, btns, btn_count, absbits, keybits);

    while (1) {
        if (read(fd, &ev, sizeof(ev))==sizeof(ev)) {
            if (ev.type == EV_KEY) {
                if (ev.code >= BTN_JOYSTICK) {
                    bval[ev.code - BTN_JOYSTICK]=ev.value;
                }
            }
            if (ev.type == EV_ABS) {
                aval[ev.code]=ev.value;
            }
        }
        print_data(aval, bval, axes, btns, absbits, keybits);
    }
    printf("\n");
    return 0;
}
