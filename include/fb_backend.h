#ifndef FB_BACKEND_H
#define FB_BACKEND_H

#include "canvas.h"

bool create_buffer(buffer *fb, const char *device);

void destroy_buffer(buffer *fb);

#endif