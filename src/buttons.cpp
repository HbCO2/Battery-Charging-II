#include "buttons.h"

Buttons::Buttons(uint8_t pin_add, uint8_t pin_sub,
                 uint8_t pin_up, uint8_t pin_down,
                 uint8_t pin_ok, uint8_t pin_back){
    button_add.pin = pin_add;
    button_back.pin = pin_back;
    button_sub.pin = pin_sub;
    button_up.pin = pin_up;
    button_down.pin = pin_down;
    button_ok.pin = pin_ok;
    
}

void Buttons::begin() {
    pinMode(button_add.pin,  INPUT_PULLUP);
    pinMode(button_back.pin, INPUT_PULLUP);
    pinMode(button_sub.pin,  INPUT_PULLUP);
    pinMode(button_up.pin,   INPUT_PULLUP);
    pinMode(button_down.pin, INPUT_PULLUP);
    pinMode(button_ok.pin,   INPUT_PULLUP);
}


void Buttons::loop() {
    update_one_button(button_add);
    update_one_button(button_back);
    update_one_button(button_sub);
    update_one_button(button_up);
    update_one_button(button_down);
    update_one_button(button_ok);
}

int Buttons::event_check(uint8_t button_number) {
    button* but = nullptr;
    if(button_number == 1) but = &button_add;
    if(button_number == 2) but = &button_back;
    if(button_number == 3) but = &button_sub;
    if(button_number == 4) but = &button_up;
    if(button_number == 5) but = &button_down;
    if(button_number == 6) but = &button_ok;

    if(but == nullptr) return -1; //invalid choice lmao, you think you're smart?
    
    uint8_t selected_event = but->event;
    but->event = 0;
    return selected_event;
}

void Buttons::update_one_button(button &but){
    bool raw = digitalRead(but.pin);

    // Accept ONLY changed values
    if(raw != but.last_read_level){
        but.time_last_debounce = now;
        but.last_read_level = raw;
    }

    // Accept only if stable for time_debounce
    if(now - but.time_last_debounce >= TIME_DEBOUNCE){
        if(raw != but.stable_level){
            but.stable_level = raw;
            but.state = (but.stable_level == LOW) ? BUTTON_PRESSED : BUTTON_RELEASED;
        }
    }

    // FSM
    switch(but.state){
        case BUTTON_PRESSED:
            but.time_press_start = now;
            but.event = 0;
            but.state = BUTTON_HELD;
            break;

        case BUTTON_HELD:
            if(but.stable_level == LOW && (now - but.time_press_start >= TIME_HOLD)){
                but.event = 2;
                but.state = BUTTON_IDLE;
            }
            break;

        case BUTTON_RELEASED:
            if(but.stable_level == HIGH){
                if(now - but.time_press_start < TIME_HOLD) but.event = 1;
                but.state = BUTTON_IDLE;
            }
            break;

        case BUTTON_IDLE:
        default:
            break;
    }
}