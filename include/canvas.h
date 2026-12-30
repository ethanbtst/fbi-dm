#ifndef CANVAS_H
#define CANVAS_H

#include <stdbool.h>
#include <stdint.h>

// Software rendering canvas: types, drawing primitives, and 3D object
// helpers. Backend-independent; the framebuffer memory itself is owned
// by the active backend (fb_backend.c or drm_backend.c).

#define ARRAY_LEN(arr) sizeof(arr) / sizeof(arr[0])

typedef struct {
    int x;
    int y;
} point;

typedef struct {
    float x;
    float y;
    float z;
} vertex;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} colour;

typedef struct {
    int w;
    int h;
    unsigned char *p;
} texture;

typedef struct {
    int v[3];
    float uv[3][2];
    colour c;
} triangle;

typedef struct {
    vertex *vertices;
    size_t vertex_count;
    triangle *triangles;
    size_t triangle_count;
    point *projected;
    texture *texture;
} object;

typedef struct {
    char *fbp;
    char *back_buffer;
    float *depth_buffer;
    int fd;
    int w;
    int h;
    int line_length;
    int bpp;
    int screensize;
} buffer;

extern buffer canvas;
extern const float viewport_h;
extern const float projection_distance;
extern float viewport_w;
extern vertex camera_position;
extern float projection_center_x;
extern float projection_center_y;

bool load_texture(texture *tex, const char *filename);

void destroy_texture(texture *tex);

bool resize_texture(texture *tex, int max_width, int max_height);

void swap_points(point *p0, point *p1);

void put_pixel(int x, int y, colour c);

void draw2drectangle(int posX, int posY, int width, int height);

void clear();

void present();

void clear_region(int x, int y, int width, int height);

void present_region(int x, int y, int width, int height);

int *interpolate(int i0, int d0, int i1, int d1);

void draw_line(point p0, point p1, colour c);

void draw_wire_triangle(point p0, point p1, point p2, colour c);

void draw_filled_triangle(point p0, point p1, point p2, colour c);

point viewport_to_canvas(float x, float y);

point project_vertex(vertex v);

vertex screen_to_world(float x, float y, float depth);

/* Fits an object's XY bounds into a screen-pixel rectangle, preserving aspect. */
bool fit_object_to_area(object *obj, float left, float top, float width,
                        float height, float depth);

void set_projection_center(float x, float y);

void draw2drectangle_texture(int posX, int posY, int width, int height,
                             const texture *tex);

void render_triangle(triangle tri, const point *projected,
                     const vertex *vertices, const texture *tex);

void render_object(object *obj);

void render_wire_object(object *obj);

void translate_object(object *obj, float x, float y, float z);

void xz_rotate_object(object *obj, float angle);

void xy_rotate_object(object *obj, float angle);

void yz_rotate_object(object *obj, float angle);

void rotate_object(object *obj, float x_angle, float y_angle, float z_angle);

#endif