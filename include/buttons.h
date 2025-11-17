#pragma once
#include <Arduino.h>

// WARNING: AVOID SHORTENING 'button' TO 4 LETTERS!

// For easy reference
#define BUTTON_ADD 1
#define BUTTON_BACK 2
#define BUTTON_SUB 3
#define BUTTON_UP 4
#define BUTTON_DOWN 5
#define BUTTON_OK 6

enum BUTTON_STATE {
    BUTTON_IDLE = 0,
    BUTTON_PRESSED,
    BUTTON_HELD,
    BUTTON_RELEASED
};

struct button{
    uint8_t pin;
    BUTTON_STATE state;
    bool stable_level;
    bool last_read_level;
    uint64_t time_last_debounce;
    uint64_t time_press_start;
    uint8_t event; // 0 - none, 1 - pressed, 2 - held
};

// Use "now" variable from main.cpp
extern uint64_t now; // is just millis()

class Buttons {
    public:
    Buttons(uint8_t pin_add, uint8_t pin_sub,
            uint8_t pin_up, uint8_t pin_down,
            uint8_t pin_ok, uint8_t pin_back);
    void begin();
    void loop();
    int event_check(uint8_t button_number);
    
    private:
    void update_one_button(button &but);

    static constexpr uint16_t TIME_DEBOUNCE = 10;
    static constexpr uint16_t TIME_HOLD = 400;
    
    button button_add {0, BUTTON_IDLE, 0, 0, 0, 0, 0};
    button button_back{0, BUTTON_IDLE, 0, 0, 0, 0, 0};
    button button_sub {0, BUTTON_IDLE, 0, 0, 0, 0, 0};
    button button_up  {0, BUTTON_IDLE, 0, 0, 0, 0, 0};
    button button_down{0, BUTTON_IDLE, 0, 0, 0, 0, 0};
    button button_ok  {0, BUTTON_IDLE, 0, 0, 0, 0, 0};
};