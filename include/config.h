#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

extern char opt_small_pic[255];
extern char opt_big_pic[255];
extern int opt_small_max_h;
extern int opt_small_max_w;
extern int opt_big_max_h;
extern int opt_big_max_w;
extern bool opt_spin;
extern float opt_rot_period;

extern bool opt_hostname;
extern bool opt_kernel;
extern char opt_top_text[255];
extern char opt_date[255];
extern char opt_time[255];
extern bool opt_battery;
extern bool opt_brightness;

extern int opt_blank_timeout;
extern char opt_backend[32];
extern int opt_fps;

void default_config(void);
void set_distro_logo(void);
void get_config(void);

#endif
