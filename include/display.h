#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "battery_logo.h"

// Display configuration
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C
#define PIN_SCL 22
#define PIN_SDA 21

extern Adafruit_SH1106G display;
extern uint64_t now;
extern uint64_t time_anim_battery_11_18_1;
extern uint64_t time_anim_battery_11_18_2;
extern uint64_t time_anim_battery_11_18_3;

void setup_display();
void loop_display();
void i2c_bus_recover();
void anim_battery_11_18(bool redraw = 0);

// Helper functions
void display_print_middle(const char *text, bool print_from_current_cursor = 0);
void display_print_right(const char *text, const char *infil = nullptr);