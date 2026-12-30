#ifndef DRM_BACKEND_H
#define DRM_BACKEND_H

#include "canvas.h"

bool create_buffer_drm(buffer *fb, const char *device);

void blank_monitors_drm(void);

void unblank_monitors_drm(void);

#endif