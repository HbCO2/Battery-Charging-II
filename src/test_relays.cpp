#include "test_relays.h"

void test_relays(uint8_t PIN_RELAY_IN1, uint8_t PIN_RELAY_IN2, uint8_t PIN_RELAY_IN3,
                 uint8_t PIN_RELAY_OUT1, uint8_t PIN_RELAY_OUT2, uint8_t PIN_RELAY_OUT3) {

    
    pinMode(PIN_RELAY_IN1, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_IN2, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_IN3, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_OUT1, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_OUT2, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_OUT3, GPIO_MODE_INPUT_OUTPUT);
    
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextColor(SH110X_WHITE);

    display_print_middle("MODULE TEST: RELAYS");
    display.drawLine(0, 10, 127, 10, SH110X_WHITE);
      
    display.display();
    delay(1000);

    // Test each relays, half second on, half second off
    while(true){
        // Input 1
        display.setCursor(0, 12);
        display.println("Testing Relay IN 1");
        display.display();
        digitalWrite(PIN_RELAY_IN1, HIGH);
        delay(1000);
        digitalWrite(PIN_RELAY_IN1, LOW);
        delay(1000);

        // Input 2
        display.println("Testing Relay IN 2");
        display.display();
        digitalWrite(PIN_RELAY_IN2, HIGH);
        delay(1000);
        digitalWrite(PIN_RELAY_IN2, LOW);
        delay(1000);

        // Input 3
        display.println("Testing Relay IN 3");
        display.display();
        digitalWrite(PIN_RELAY_IN3, HIGH);
        delay(1000);
        digitalWrite(PIN_RELAY_IN3, LOW);
        delay(1000);

        // Output 1
        display.println("Testing Relay OUT 1");
        display.display();
        digitalWrite(PIN_RELAY_OUT1, HIGH);
        delay(1000);
        digitalWrite(PIN_RELAY_OUT1, LOW);
        delay(1000);

        // Output 2
        display.println("Testing Relay OUT 2");
        display.display();
        digitalWrite(PIN_RELAY_OUT2, HIGH);
        delay(1000);
        digitalWrite(PIN_RELAY_OUT2, LOW);
        delay(1000);

        // Output 3
        display.println("Testing Relay OUT 3");
        display.display();
        digitalWrite(PIN_RELAY_OUT3, HIGH);
        delay(1000);
        digitalWrite(PIN_RELAY_OUT3, LOW);
        delay(1000);

        delay(2000);
        display.fillRect(0, 12, 128, 64-12, SH110X_BLACK);
        display.display();
    }





}