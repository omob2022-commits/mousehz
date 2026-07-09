/*
 * mousehz - measure real mouse polling rate via evdev
 *
 * Build:  gcc -O2 -o mousehz mousehz.c
 * Run:    sudo ./mousehz
 *
 * Reads all /dev/input/eventN devices, watches for EV_REL/EV_ABS
 * motion events, and reports the instantaneous and rolling-average
 * Hz for each device that produces movement.
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/epoll.h>
#include <sys/ioctl.h>
#include <dirent.h>
#include <time.h>
#include <signal.h>

#define EVDEV_ROOT "/dev/input"
#define MAX_DEVICES 32
#define HISTORY 32

typedef struct {
    int fd;
    char name[256];
    struct timespec last_time;
    int seen_first;
    double latest_hz;
    double history[HISTORY];
    int hist_count;
    int hist_pos;
} device_t;

static device_t devices[MAX_DEVICES];
static int num_devices = 0;
static volatile sig_atomic_t running = 1;

static void handle_sigint(int sig) {
    (void)sig;
    running = 0;
}

static void add_device(const char *path) {
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return;

    char name[256] = {0};
    if (ioctl(fd, EVIOCGNAME(sizeof(name)), name) < 0) {
        close(fd);
        return;
    }

    /* only keep devices that report relative or absolute motion (mice/trackpads) */
    unsigned long evbits = 0;
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), &evbits) < 0) {
        close(fd);
        return;
    }
    int has_rel = evbits & (1 << EV_REL);
    int has_abs = evbits & (1 << EV_ABS);
    if (!has_rel && !has_abs) {
        close(fd);
        return;
    }

    if (num_devices >= MAX_DEVICES) {
        close(fd);
        return;
    }

    device_t *d = &devices[num_devices];
    d->fd = fd;
    strncpy(d->name, name, sizeof(d->name) - 1);
    d->seen_first = 0;
    d->latest_hz = 0;
    d->hist_count = 0;
    d->hist_pos = 0;
    memset(d->history, 0, sizeof(d->history));
    num_devices++;
}

static void scan_devices(void) {
    DIR *dir = opendir(EVDEV_ROOT);
    if (!dir) {
        fprintf(stderr, "Cannot open %s (are you root?)\n", EVDEV_ROOT);
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir))) {
        if (strncmp(entry->d_name, "event", 5) == 0) {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s", EVDEV_ROOT, entry->d_name);
            add_device(path);
        }
    }
    closedir(dir);
}

static double rolling_average(device_t *d) {
    if (d->hist_count == 0) return 0;
    double sum = 0;
    for (int i = 0; i < d->hist_count; i++) sum += d->history[i];
    return sum / d->hist_count;
}

int main(void) {
    signal(SIGINT, handle_sigint);

    if (geteuid() != 0) {
        fprintf(stderr, "This needs root access to read /dev/input/*. Run with sudo.\n");
        return 1;
    }

    scan_devices();

    if (num_devices == 0) {
        fprintf(stderr, "No pointer devices found.\n");
        return 1;
    }

    int epfd = epoll_create1(0);
    if (epfd < 0) {
        perror("epoll_create1");
        return 1;
    }

    for (int i = 0; i < num_devices; i++) {
        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.u32 = (unsigned)i;
        epoll_ctl(epfd, EPOLL_CTL_ADD, devices[i].fd, &ev);
    }

    printf("Monitoring %d pointer device(s). Move your mouse. Press Ctrl-C to exit.\n\n", num_devices);

    struct epoll_event events[MAX_DEVICES];
    struct input_event ie;
    int any_active = 0;

    while (running) {
        int nfds = epoll_wait(epfd, events, MAX_DEVICES, 200);

        for (int i = 0; i < nfds; i++) {
            int idx = (int)events[i].data.u32;
            device_t *d = &devices[idx];

            ssize_t n;
            while ((n = read(d->fd, &ie, sizeof(ie))) == (ssize_t)sizeof(ie)) {
                if (ie.type == EV_REL || ie.type == EV_ABS) {
                    struct timespec now;
                    clock_gettime(CLOCK_MONOTONIC, &now);

                    if (d->seen_first) {
                        double elapsed_ms =
                            (now.tv_sec - d->last_time.tv_sec) * 1000.0 +
                            (now.tv_nsec - d->last_time.tv_nsec) / 1000000.0;

                        if (elapsed_ms > 0.05) {
                            double hz = 1000.0 / elapsed_ms;
                            d->latest_hz = hz;
                            d->history[d->hist_pos] = hz;
                            d->hist_pos = (d->hist_pos + 1) % HISTORY;
                            if (d->hist_count < HISTORY) d->hist_count++;
                            any_active = 1;
                        }
                    }
                    d->last_time = now;
                    d->seen_first = 1;
                }
            }
        }

        if (any_active) {
            printf("\033[2J\033[H");
            printf("Press Ctrl-C to exit.\n\n");
            for (int i = 0; i < num_devices; i++) {
                device_t *d = &devices[i];
                if (d->hist_count > 0) {
                    printf("%-40s  latest: %5.0f Hz   avg: %5.0f Hz\n",
                           d->name, d->latest_hz, rolling_average(d));
                }
            }
            fflush(stdout);
        }
    }

    printf("\nExiting.\n");
    for (int i = 0; i < num_devices; i++) close(devices[i].fd);
    close(epfd);
    return 0;
}
