#ifndef TERM_H
#define TERM_H
#include <termios.h>
#include <stddef.h>
#include <stdbool.h>
#include <signal.h>
#include "fb_canvas.h"

typedef struct {
    char *name;
    char buffer[255];
    bool show;
} input_buffer;

typedef struct {
    int col;
    int row;
} cursor;

// Clears and sets up terminal attributes. Also saves previous term attributes
// in `struct termios saved_term`
void setup_term();

// Moves the cursor to a given location
bool move_cur(cursor *cur, int row, int col);

// Reads one terminal key, including navigation and function-key escape sequences
int readkey(void);

// Queries the terminal for the current cursor position
cursor get_cur(void);
#define get_row() get_cur().row
#define get_col() get_cur().col

void cleanup(texture *textures[], int texture_count, struct termios *term,
             buffer *buffer);

void key_loop(input_buffer *input_buffers, size_t input_count);

void toggle_echo(bool enabled);

#define KEY_BACKSPACE 127
#define KEY_LEFT 0x101
#define KEY_RIGHT 0x102
#define KEY_F1 0x103
#define KEY_F2 0x104
#define KEY_F3 0x105
#define KEY_F4 0x106
#define clear_line() printf("\x1b[K")
#define move(row, col) move_cur(cur, row, col)
#define echo()             \
    {                      \
        toggle_echo(true); \
    }
#define no_echo()           \
    {                       \
        toggle_echo(false); \
    }

extern cursor *cur;
extern struct termios current_term;
extern struct termios saved_term;
extern size_t cur_buff;
extern volatile sig_atomic_t input_activity;
#endif