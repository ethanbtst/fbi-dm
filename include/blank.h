#ifndef BLANK_H
#define BLANK_H

#include <signal.h>

// Set by the keyboard thread on any keypress; consumed by the display loop
extern volatile sig_atomic_t input_activity;

// Blanks all monitors via FBIOBLANK
void blank_monitors(void);

// Unblanks all monitors via FBIOBLANK
void unblank_monitors(void);

#endif