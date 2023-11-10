#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#define open __open_temp
#define openat __openat_temp
#include <fcntl.h>
#undef open
#undef openat
#include <stddef.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <linux/input.h>
#include <linux/joystick.h>
#include <unistd.h>

#define INPUT_MAJOR   13
#define JOYMAP_VENDOR 0x00ff
#ifndef ULONG_BITS
#define ULONG_BITS (8 * sizeof (unsigned long))
#endif
#define EV_UL        (1 + EV_MAX / ULONG_BITS)


static int (*libc_open)(const char *pathname, int flags, mode_t mode) = NULL;

static int (*libc_openat)(int dirfd, const char *pathname, int flags, mode_t mode) = NULL;


static int has_bit(unsigned long data[], const size_t bit) {
    return !!(data[bit / ULONG_BITS] & (1uL << (bit % ULONG_BITS)));
}

int open(const char *pathname, int flags, mode_t mode) {
    int fd;
    int r;
    struct stat statbuf;
    struct input_id id;
    char namebuf[128] = { 0 };
    unsigned long evbit[EV_UL] = { 0 };

    if (libc_open == NULL) {
        libc_open = dlsym(RTLD_NEXT, "open");
    }

    if (stat(pathname, &statbuf) == 0) {
        if ((statbuf.st_mode & S_IFMT) == S_IFCHR) {
            // Check for input device
            if (major(statbuf.st_rdev) == INPUT_MAJOR) {
                fd = libc_open(pathname, flags, mode);
                if (fd < 0) {
                    return fd;
                }
                if (minor(statbuf.st_rdev) < 64) {
                    r = ioctl(fd, JSIOCGNAME(sizeof(namebuf)), namebuf);
                    if (r < 0) {
                        return fd;
                    }
                    if (strncmp(namebuf, "JOYMAP Joystick", 14) == 0) {
                        return fd;
                    }
                    close(fd);
                    errno = EACCES;
                    return -1;
                } else {
                    r = ioctl(fd, EVIOCGBIT(0, sizeof(evbit)), evbit);
                    if (r < 0) {
                        return fd;
                    }
                    if ((!has_bit(evbit, EV_ABS)) || (!has_bit(evbit, EV_KEY))) {
                        return fd;
                    }

                    r = ioctl(fd, EVIOCGID, &id);
                    if (r < 0) {
                        return fd;
                    }
                    // Skip the code device
                    if ((id.vendor == JOYMAP_VENDOR) && (id.product != 0x0) && (id.bustype == BUS_VIRTUAL)) {
                        return fd;
                    }
                    close(fd);
                    errno = EACCES;
                    return -1;
                }
            }
        }
    }

    return libc_open(pathname, flags, mode);
}

int openat(int dirfd, const char *pathname, int flags, mode_t mode) {
    int fd;
    int r;
    struct stat statbuf;
    struct input_id id;
    char namebuf[128] = { 0 };
    unsigned long evbit[EV_UL] = { 0 };

    if (libc_openat == NULL) {
        libc_openat = dlsym(RTLD_NEXT, "openat");
    }

    r = fstatat(dirfd, pathname, &statbuf,
                flags & (AT_EMPTY_PATH | AT_NO_AUTOMOUNT | AT_SYMLINK_NOFOLLOW));

    if (r == 0) {
        if ((statbuf.st_mode & S_IFMT) == S_IFCHR) {
            // Check for input device
            if (major(statbuf.st_rdev) == INPUT_MAJOR) {
                fd = libc_openat(dirfd, pathname, flags, mode);
                if (fd < 0) {
                    return fd;
                }
                if (minor(statbuf.st_rdev) < 64) {
                    r = ioctl(fd, JSIOCGNAME(sizeof(namebuf)), namebuf);
                    if (r < 0) {
                        return fd;
                    }
                    if (strncmp(namebuf, "JOYMAP Joystick", 14) == 0) {
                        return fd;
                    }
                    close(fd);
                    errno = EACCES;
                    return -1;
                } else {
                    r = ioctl(fd, EVIOCGBIT(0, sizeof(evbit)), evbit);
                    if (r < 0) {
                        return fd;
                    }
                    if ((!has_bit(evbit, EV_ABS)) || (!has_bit(evbit, EV_KEY))) {
                        return fd;
                    }

                    r = ioctl(fd, EVIOCGID, &id);
                    if (r < 0) {
                        return fd;
                    }
                    // Skip the code device
                    if ((id.vendor == JOYMAP_VENDOR) && (id.product != 0x0) && (id.bustype == BUS_VIRTUAL)) {
                        return fd;
                    }
                    close(fd);
                    errno = EACCES;
                    return -1;
                }
            }
        }
    }

    return libc_openat(dirfd, pathname, flags, mode);
}
