#pragma once
#include <Arduino.h>
#include "display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

void test_buttons(uint8_t PIN_BUTTON_ADD, uint8_t PIN_BUTTON_SUB,
                  uint8_t PIN_BUTTON_UP, uint8_t PIN_BUTTON_DOWN,
                  uint8_t PIN_BUTTON_OK, uint8_t PIN_BUTTON_BACK);