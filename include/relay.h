/*
Relay control class for 3 Inputs and 3 Outputs
Rules:
1. No input can be connected to more than one output at a time
2. No output can be connected to more than one input at a time
3. Input and output must be different

Safety checks:
1. Input and output must be in range 1-3
2. Input and output cannot be the same
3. No two inputs or outputs can be HIGH at the same time
4. All relays are set to LOW before any operation
5. Interrupts are disabled during relay switching to prevent timing issues
6. A short delay is added after setting all relays to LOW to allow them to settle
7. Error codes are returned for invalid operations
8. Relay pins are defined as GPIO_MODE_INPUT_OUTPUT in pinMode() for continous state checking
*/

#pragma once
#include <Arduino.h>


class Relay {
    public:
    Relay(uint8_t in1, uint8_t in2, uint8_t in3,
          uint8_t out1, uint8_t out2, uint8_t out3);
    int begin(); // To initialize relay pins
    int select(int input, int output); // To select input and output
    int loop_relay(uint64_t now); // For continuous error checking
    void panic();

    private:
    uint8_t PIN_RELAY_IN1;
    uint8_t PIN_RELAY_IN2;
    uint8_t PIN_RELAY_IN3;
    uint8_t PIN_RELAY_OUT1;
    uint8_t PIN_RELAY_OUT2;
    uint8_t PIN_RELAY_OUT3;

    uint8_t selected_in;
    uint8_t selected_out;

    uint8_t TIME_SETTLE = 10; // milliseconds
    uint64_t last_check_time = 0;
    uint8_t TIME_CHECK = 20; // For loop_relay() checks, 50 checks per second
    

};