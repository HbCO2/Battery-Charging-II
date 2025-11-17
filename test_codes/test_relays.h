#pragma once
#include <Arduino.h>
#include "display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

void test_relays(uint8_t PIN_RELAY_IN1, uint8_t PIN_RELAY_IN2, uint8_t PIN_RELAY_IN3,
                 uint8_t PIN_RELAY_OUT1, uint8_t PIN_RELAY_OUT2, uint8_t PIN_RELAY_OUT3);