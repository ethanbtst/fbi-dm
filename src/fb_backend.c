// Legacy /dev/fb0 framebuffer backend: opens the framebuffer device,
// maps it, and allocates the back/depth buffers for the canvas.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <errno.h>
#include <math.h>

#include "fb_backend.h"
#include "canvas.h"

bool create_buffer(buffer *fb, const char *device)
{
    if (fb == NULL || device == NULL)
        return false;

    *fb = (buffer){ .fd = -1 };
    fb->fd = open(device, O_RDWR);
    if (fb->fd == -1) {
        perror("Failed to open framebuffer device");
        return false;
    }

    struct fb_var_screeninfo vinfo;
    if (ioctl(fb->fd, FBIOGET_VSCREENINFO, &vinfo) == -1) {
        perror("Failed to get variable screen info");
        close(fb->fd);
        fb->fd = -1;
        return false;
    }

    struct fb_fix_screeninfo finfo;
    if (ioctl(fb->fd, FBIOGET_FSCREENINFO, &finfo) == -1) {
        perror("Failed to get fixed screen info");
        close(fb->fd);
        fb->fd = -1;
        return false;
    }

    fb->w = (int)vinfo.xres;
    fb->h = (int)vinfo.yres;
    fb->bpp = (int)vinfo.bits_per_pixel;
    fb->line_length = (int)finfo.line_length;
    fb->screensize = fb->line_length * fb->h;
    if (fb->w <= 0 || fb->h <= 0 ||
        (size_t)fb->w > SIZE_MAX / (size_t)fb->h / sizeof(*fb->depth_buffer)) {
        fprintf(stderr, "Invalid framebuffer dimensions\n");
        close(fb->fd);
        fb->fd = -1;
        return false;
    }
    if (fb->h > 0)
        viewport_w = viewport_h * (float)fb->w / (float)fb->h;
    projection_center_x = (float)fb->w / 2.0f;
    projection_center_y = (float)fb->h / 2.0f;
    fb->fbp = mmap(NULL, fb->screensize, PROT_READ | PROT_WRITE, MAP_SHARED,
                   fb->fd, 0);

    if (fb->fbp == MAP_FAILED) {
        perror("Failed to mmap framebuffer device");
        fb->fbp = NULL;
        close(fb->fd);
        fb->fd = -1;
        return false;
    }

    fb->back_buffer = malloc((size_t)fb->screensize);
    if (fb->back_buffer == NULL) {
        munmap(fb->fbp, fb->screensize);
        fb->fbp = NULL;
        close(fb->fd);
        fb->fd = -1;
        return false;
    }
    size_t pixel_count = (size_t)fb->w * (size_t)fb->h;
    fb->depth_buffer = malloc(pixel_count * sizeof(*fb->depth_buffer));
    if (fb->depth_buffer == NULL) {
        perror("Failed to allocate depth buffer");
        free(fb->back_buffer);
        fb->back_buffer = NULL;
        munmap(fb->fbp, fb->screensize);
        fb->fbp = NULL;
        close(fb->fd);
        fb->fd = -1;
        return false;
    }
    for (size_t i = 0; i < pixel_count; ++i)
        fb->depth_buffer[i] = INFINITY;
    memset(fb->back_buffer, 0, (size_t)fb->screensize);
    if (fb != &canvas)
        canvas = *fb;

    return true;
}

void destroy_buffer(buffer *fb)
{
    if (fb == NULL)
        return;
    if (fb->back_buffer != NULL) {
        free(fb->back_buffer);
        fb->back_buffer = NULL;
    }
    free(fb->depth_buffer);
    fb->depth_buffer = NULL;
    if (fb->fbp != NULL)
        munmap(fb->fbp, fb->screensize);
    if (fb->fd != -1)
        close(fb->fd);

    *fb = (buffer){ .fd = -1 };
    fb->fd = -1;
}