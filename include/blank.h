#ifndef BLANK_H
#define BLANK_H

#include <signal.h>

// Set by the keyboard thread on any keypress; consumed by the display loop
extern volatile sig_atomic_t input_activity;

// Blanks all monitors after checking backend
void blank_monitors(void);

// Unblanks all monitors after checking backend
void unblank_monitors(void);

#endif