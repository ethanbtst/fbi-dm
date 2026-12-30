#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <linux/fb.h>

#include "blank.h"
#include "config.h"
#include "drm_backend.h"
#include "canvas.h"

volatile sig_atomic_t input_activity;

void blank_monitors(void)
{
    if (strcmp(opt_backend, "drm") == 0) {
        blank_monitors_drm();
    } else {
        if (ioctl(canvas.fd, FBIOBLANK, FB_BLANK_POWERDOWN) == -1)
            perror("Failed to blank monitors");
    }
}

void unblank_monitors(void)
{
    if (strcmp(opt_backend, "drm") == 0) {
        unblank_monitors_drm();
    } else {
        if (ioctl(canvas.fd, FBIOBLANK, FB_BLANK_UNBLANK) == -1)
            perror("Failed to unblank monitors");
    }
}