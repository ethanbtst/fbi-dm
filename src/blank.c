#include <stdio.h>
#include <sys/ioctl.h>

#include "blank.h"
#include "fb_canvas.h"

volatile sig_atomic_t input_activity;

void blank_monitors(void)
{
    if (ioctl(canvas.fd, FBIOBLANK, FB_BLANK_POWERDOWN) == -1)
        perror("Failed to blank monitors");
}

void unblank_monitors(void)
{
    if (ioctl(canvas.fd, FBIOBLANK, FB_BLANK_UNBLANK) == -1)
        perror("Failed to unblank monitors");
}