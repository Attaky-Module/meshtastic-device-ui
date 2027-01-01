// Symbols the linked view and Portduino code expect from a host application
#include "lvgl.h"

bool realHardware = false;
void gpioIdle() {}

extern const lv_image_dsc_t mouse_cursor_icon;
const lv_image_dsc_t mouse_cursor_icon = {};
