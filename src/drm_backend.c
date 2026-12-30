#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/mman.h>
#include <errno.h>
#include <math.h>

#include <xf86drm.h>
#include <xf86drmMode.h>

#include "drm_backend.h"
#include "canvas.h"

#define MAX_CRTCS 8
#define MAX_DRM_DEVICES 16
#define DRM_DIR "/dev/dri"

static int drm_fd = -1;
static drmModeRes *drm_resources = NULL;

static uint32_t saved_crtc_ids[MAX_CRTCS];
static uint32_t saved_connector_ids[MAX_CRTCS];
static uint32_t saved_buffer_ids[MAX_CRTCS];
static uint32_t saved_positions_x[MAX_CRTCS];
static uint32_t saved_positions_y[MAX_CRTCS];
static drmModeModeInfo saved_modes[MAX_CRTCS];
static bool saved_mode_valids[MAX_CRTCS];
static int saved_crtc_count = 0;

static bool drm_device_has_display(const char *path)
{
    int fd = open(path, O_RDWR | O_CLOEXEC);
    if (fd == -1) {
        fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd == -1)
            return false;
    }

    bool usable = false;
    if (drmIsKMS(fd)) {
        drmModeRes *res = drmModeGetResources(fd);
        if (res != NULL) {
            for (int i = 0; i < res->count_connectors && !usable; i++) {
                drmModeConnector *conn =
                    drmModeGetConnector(fd, res->connectors[i]);
                if (conn == NULL)
                    continue;
                if (conn->connection == DRM_MODE_CONNECTED &&
                    conn->count_modes > 0)
                    usable = true;
                drmModeFreeConnector(conn);
            }
            drmModeFreeResources(res);
        }
    }

    close(fd);
    return usable;
}

static int discover_drm_devices(const char *device, char paths[][64])
{
    int count = 0;

    if (device != NULL) {
        snprintf(paths[count], 64, "%s", device);
        return 1;
    }

    DIR *dir = opendir(DRM_DIR);
    if (dir == NULL) {
        fprintf(stderr, "Failed to open %s: %s\n", DRM_DIR,
                strerror(errno));
        return 0;
    }

    char cards[MAX_DRM_DEVICES][64];
    int card_indices[MAX_DRM_DEVICES];
    int card_count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && card_count < MAX_DRM_DEVICES) {
        int index;
        // Device names are at most 255 bytes; cardN fits well within 64
        if (strlen(entry->d_name) < 32 &&
            sscanf(entry->d_name, "card%d", &index) == 1 && index >= 0) {
            snprintf(cards[card_count], sizeof(cards[0]), "%s/%s", DRM_DIR,
                     entry->d_name);
            card_indices[card_count] = index;
            card_count++;
        }
    }
    closedir(dir);

    if (card_count == 0) {
        fprintf(stderr, "No DRM device nodes found in %s\n", DRM_DIR);
        return 0;
    }

    for (int pass = 0; pass <= 1 && count < MAX_DRM_DEVICES; pass++) {
        for (int i = 0; i < card_count && count < MAX_DRM_DEVICES; i++) {
            bool is_render_node = card_indices[i] > 0;
            if ((pass == 0) == is_render_node &&
                drm_device_has_display(cards[i])) {
                memcpy(paths[count], cards[i], strlen(cards[i]) + 1);
                count++;
            }
        }
    }

    return count;
}

static void drm_release(void)
{
    if (drm_resources != NULL) {
        drmModeFreeResources(drm_resources);
        drm_resources = NULL;
    }
    if (drm_fd != -1) {
        close(drm_fd);
        drm_fd = -1;
    }
    saved_crtc_count = 0;
}

// Finds the connector currently driving the given CRTC, if any.
static uint32_t drm_connector_for_crtc(uint32_t crtc_id)
{
    for (int c = 0; c < drm_resources->count_connectors; c++) {
        drmModeConnector *conn =
            drmModeGetConnector(drm_fd, drm_resources->connectors[c]);
        if (conn == NULL)
            continue;

        uint32_t conn_id = 0;
        for (int e = 0; e < conn->count_encoders; e++) {
            drmModeEncoder *enc =
                drmModeGetEncoder(drm_fd, conn->encoders[e]);
            if (enc == NULL)
                continue;
            if (enc->crtc_id == crtc_id) {
                conn_id = conn->connector_id;
                drmModeFreeEncoder(enc);
                break;
            }
            drmModeFreeEncoder(enc);
        }
        drmModeFreeConnector(conn);
        if (conn_id != 0)
            return conn_id;
    }
    return 0;
}

// Maps the console framebuffer for CPU access. Returns 0 on success with
// the mapping offset in *offset, or -1 on failure.
static int drm_map_console_fb(drmModeFB2 *console_fb, off_t *offset)
{
    struct drm_mode_map_dumb map_req = { 0 };
    map_req.handle = console_fb->handles[0];

    if (drmIoctl(drm_fd, DRM_IOCTL_MODE_MAP_DUMB, &map_req) == 0) {
        *offset = map_req.offset;
        return 0;
    }
    if (errno != ENOENT && errno != EINVAL && errno != ENODEV) {
        fprintf(stderr, "Failed to map console framebuffer: %s\n",
                strerror(errno));
        return -1;
    }

    // Not a dumb buffer; try importing it via GEM flink/name.
    struct drm_gem_flink flink_req = { 0 };
    flink_req.handle = console_fb->handles[0];
    uint64_t flink_name = 0;
    if (drmIoctl(drm_fd, DRM_IOCTL_GEM_FLINK, &flink_req) != 0)
        return -1;

    struct drm_gem_open open_req = { 0 };
    open_req.name = flink_name;
    if (drmIoctl(drm_fd, DRM_IOCTL_GEM_OPEN, &open_req) != 0)
        return -1;

    map_req.handle = open_req.handle;
    if (drmIoctl(drm_fd, DRM_IOCTL_MODE_MAP_DUMB, &map_req) != 0) {
        close(open_req.handle);
        return -1;
    }

    *offset = map_req.offset;
    return 0;
}

static bool drm_try_device(const char *path, buffer *fb)
{
    fb->fd = open(path, O_RDWR | O_CLOEXEC);
    if (fb->fd == -1) {
        fprintf(stderr, "Failed to open DRM device '%s': %s\n", path,
                strerror(errno));
        return false;
    }
    drm_fd = fb->fd;

    drm_resources = drmModeGetResources(drm_fd);
    if (drm_resources == NULL) {
        fprintf(stderr, "Failed to get DRM resources from '%s': %s\n", path,
                strerror(errno));
        drm_release();
        fb->fd = -1;
        return false;
    }

    // Find the CRTC the console is actually scanning out (buffer_id != 0).
    // This picks the right screen on multi-monitor setups.
    drmModeCrtc *active_crtc = NULL;
    for (int i = 0; i < drm_resources->count_crtcs; i++) {
        drmModeCrtc *crtc = drmModeGetCrtc(drm_fd, drm_resources->crtcs[i]);
        if (crtc == NULL)
            continue;

        if (crtc->buffer_id != 0 && crtc->mode_valid) {
            active_crtc = crtc;
            break;
        }
        drmModeFreeCrtc(crtc);
    }

    if (active_crtc == NULL) {
        fprintf(stderr, "No active CRTC found on '%s'\n", path);
        drm_release();
        fb->fd = -1;
        return false;
    }

    // Get the console's framebuffer info
    uint32_t buffer_id = active_crtc->buffer_id;
    drmModeFB2 *console_fb = drmModeGetFB2(drm_fd, buffer_id);
    drmModeFreeCrtc(active_crtc);
    if (console_fb == NULL) {
        fprintf(stderr, "Failed to get console framebuffer %u on '%s': %s\n",
                buffer_id, path, strerror(errno));
        drm_release();
        fb->fd = -1;
        return false;
    }

    fb->w = (int)console_fb->width;
    fb->h = (int)console_fb->height;
    fb->bpp = 32; // typically 32bpp XRGB
    fb->line_length = (int)console_fb->pitches[0];
    fb->screensize = fb->line_length * fb->h;

    if (fb->w <= 0 || fb->h <= 0 || fb->bpp <= 0 ||
        (size_t)fb->w > SIZE_MAX / (size_t)fb->h / sizeof(*fb->depth_buffer)) {
        fprintf(stderr, "Invalid console framebuffer dimensions on '%s'\n",
                path);
        drmModeFreeFB2(console_fb);
        drm_release();
        fb->fd = -1;
        return false;
    }

    if (fb->h > 0)
        viewport_w = viewport_h * (float)fb->w / (float)fb->h;

    projection_center_x = (float)fb->w / 2.0f;
    projection_center_y = (float)fb->h / 2.0f;

    // Map the console's framebuffer
    off_t map_offset = 0;
    if (drm_map_console_fb(console_fb, &map_offset) != 0) {
        fprintf(stderr,
                "Console framebuffer on '%s' is not a mappable dumb buffer "
                "(driver may not support CPU access)\n",
                path);
        drmModeFreeFB2(console_fb);
        drm_release();
        fb->fd = -1;
        return false;
    }

    fb->fbp = mmap(NULL, (size_t)fb->screensize, PROT_READ | PROT_WRITE,
                   MAP_SHARED, drm_fd, map_offset);

    if (fb->fbp == MAP_FAILED) {
        fprintf(stderr, "Failed to mmap console framebuffer on '%s': %s\n",
                path, strerror(errno));
        drmModeFreeFB2(console_fb);
        drm_release();
        fb->fd = -1;
        return false;
    }

    fb->back_buffer = malloc((size_t)fb->screensize);
    if (fb->back_buffer == NULL) {
        fprintf(stderr, "Failed to allocate back buffer on '%s'\n", path);
        munmap(fb->fbp, (size_t)fb->screensize);
        fb->fbp = NULL;
        drmModeFreeFB2(console_fb);
        drm_release();
        fb->fd = -1;
        return false;
    }

    size_t pixel_count = (size_t)fb->w * (size_t)fb->h;
    fb->depth_buffer = malloc(pixel_count * sizeof(*fb->depth_buffer));
    if (fb->depth_buffer == NULL) {
        fprintf(stderr, "Failed to allocate depth buffer on '%s'\n", path);
        free(fb->back_buffer);
        fb->back_buffer = NULL;
        munmap(fb->fbp, (size_t)fb->screensize);
        fb->fbp = NULL;
        drmModeFreeFB2(console_fb);
        drm_release();
        fb->fd = -1;
        return false;
    }

    for (size_t i = 0; i < pixel_count; ++i)
        fb->depth_buffer[i] = INFINITY;

    // Copy the console's current content into the back buffer so we don't
    // erase text when we present
    memcpy(fb->back_buffer, fb->fbp, (size_t)fb->screensize);

    drmModeFreeFB2(console_fb);

    // Save the state of every active CRTC so blanking covers all
    // connected monitors, not just the one we render into.
    saved_crtc_count = 0;
    for (int i = 0; i < drm_resources->count_crtcs; i++) {
        drmModeCrtc *crtc = drmModeGetCrtc(drm_fd, drm_resources->crtcs[i]);
        if (crtc == NULL)
            continue;

        if (crtc->buffer_id != 0 && crtc->mode_valid &&
            saved_crtc_count < MAX_CRTCS) {
            saved_crtc_ids[saved_crtc_count] = crtc->crtc_id;
            saved_buffer_ids[saved_crtc_count] = crtc->buffer_id;
            saved_positions_x[saved_crtc_count] = crtc->x;
            saved_positions_y[saved_crtc_count] = crtc->y;
            saved_modes[saved_crtc_count] = crtc->mode;
            saved_mode_valids[saved_crtc_count] = true;
            saved_connector_ids[saved_crtc_count] =
                drm_connector_for_crtc(crtc->crtc_id);
            saved_crtc_count++;
        }
        drmModeFreeCrtc(crtc);
    }

    if (fb != &canvas)
        canvas = *fb;

    return true;
}

bool create_buffer_drm(buffer *fb, const char *device)
{
    if (fb == NULL)
        return false;

    *fb = (buffer){ .fd = -1 };

    char paths[MAX_DRM_DEVICES][64];
    int device_count = discover_drm_devices(device, paths);
    if (device_count == 0) {
        fprintf(stderr, "No usable DRM devices found\n");
        return false;
    }

    // Try each discovered device until one fully initializes
    for (int d = 0; d < device_count; d++) {
        if (drm_try_device(paths[d], fb))
            return true;
    }

    fprintf(stderr, "Failed to initialize any DRM device\n");
    return false;
}

void blank_monitors_drm(void)
{
    if (drm_fd == -1)
        return;

    // Turn off every active CRTC so all monitors blank
    for (int i = 0; i < saved_crtc_count; i++) {
        if (drmModeSetCrtc(drm_fd, saved_crtc_ids[i], 0, 0, 0, NULL, 0,
                           NULL) == -1) {
            fprintf(stderr, "Failed to blank CRTC %u via DRM: %s\n",
                    saved_crtc_ids[i], strerror(errno));
        }
    }
}

void unblank_monitors_drm(void)
{
    if (drm_fd == -1)
        return;

    // Restore each CRTC's original framebuffer and mode
    for (int i = 0; i < saved_crtc_count; i++) {
        if (saved_buffer_ids[i] == 0)
            continue;

        uint32_t conn_id = saved_connector_ids[i];
        if (drmModeSetCrtc(drm_fd, saved_crtc_ids[i], saved_buffer_ids[i],
                           saved_positions_x[i], saved_positions_y[i],
                           conn_id != 0 ? &conn_id : NULL,
                           conn_id != 0 ? 1 : 0,
                           saved_mode_valids[i] ? &saved_modes[i] : NULL) ==
            -1) {
            fprintf(stderr, "Failed to unblank CRTC %u via DRM: %s\n",
                    saved_crtc_ids[i], strerror(errno));
        }
    }
}