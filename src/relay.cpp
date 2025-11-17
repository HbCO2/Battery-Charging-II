#include "relay.h"

Relay::Relay(uint8_t in1, uint8_t in2, uint8_t in3,
             uint8_t out1, uint8_t out2, uint8_t out3) 
    : PIN_RELAY_IN1(in1), PIN_RELAY_IN2(in2), PIN_RELAY_IN3(in3),
      PIN_RELAY_OUT1(out1), PIN_RELAY_OUT2(out2), PIN_RELAY_OUT3(out3) {
}

int Relay::begin() {
    // Initialize relay pins
    pinMode(PIN_RELAY_IN1, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_IN2, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_IN3, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_OUT1, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_OUT2, GPIO_MODE_INPUT_OUTPUT);
    pinMode(PIN_RELAY_OUT3, GPIO_MODE_INPUT_OUTPUT);

    // Set all relays to LOW initially
    digitalWrite(PIN_RELAY_IN1, LOW);
    digitalWrite(PIN_RELAY_IN2, LOW);
    digitalWrite(PIN_RELAY_IN3, LOW);
    digitalWrite(PIN_RELAY_OUT1, LOW);
    digitalWrite(PIN_RELAY_OUT2, LOW);
    digitalWrite(PIN_RELAY_OUT3, LOW);

    return 0;
}

int Relay::select(int input, int output) {

    if(input == 0 || output == 0){
        // Turn off
        selected_in = 0;
        selected_out = 0;
        digitalWrite(PIN_RELAY_IN1, LOW);
        digitalWrite(PIN_RELAY_IN2, LOW);
        digitalWrite(PIN_RELAY_IN3, LOW);
        digitalWrite(PIN_RELAY_OUT1, LOW);
        digitalWrite(PIN_RELAY_OUT2, LOW);
        digitalWrite(PIN_RELAY_OUT3, LOW);
        delay(TIME_SETTLE); // Wait for relays to settle
        return 0;
    }


    // Write everything to low
    digitalWrite(PIN_RELAY_IN1, LOW);
    digitalWrite(PIN_RELAY_IN2, LOW);
    digitalWrite(PIN_RELAY_IN3, LOW);
    digitalWrite(PIN_RELAY_OUT1, LOW);
    digitalWrite(PIN_RELAY_OUT2, LOW);
    digitalWrite(PIN_RELAY_OUT3, LOW);
    delay(TIME_SETTLE); // Wait for relays to settle

    // Rule: Only 1, 2 or 3
    if (input < 1 || input > 3 || output < 1 || output > 3) {
        return 1;
    }
    // Rule: No same input and output
    if (input == output) {
        return 2;
    }
    
    selected_in = input;
    selected_out = output;

    noInterrupts();
    // Rule: No 2 pins HIGH in input or output at the same time
    digitalWrite(PIN_RELAY_IN1, (input == 1) ? HIGH : LOW);
    digitalWrite(PIN_RELAY_IN2, (input == 2) ? HIGH : LOW);
    digitalWrite(PIN_RELAY_IN3, (input == 3) ? HIGH : LOW);

    digitalWrite(PIN_RELAY_OUT1, (output == 1) ? HIGH : LOW);
    digitalWrite(PIN_RELAY_OUT2, (output == 2) ? HIGH : LOW);
    digitalWrite(PIN_RELAY_OUT3, (output == 3) ? HIGH : LOW);

    interrupts();

    return 0;
}

int Relay::loop_relay(uint64_t now) {
    /* 0 - No error
       1 - More than one input or output active
       2 - Input and output are the same
       3 - Impossible normally (0, x) or (x, 0)
       4 - Selected relay is not high
       5 - Selected (0, 0); but >=1 relay is active
       */

    if (now - last_check_time < TIME_CHECK) {
        return -1; // Not time to check yet
    }
    else{
        last_check_time = now;
        uint8_t inputRelayStates[3];
        uint8_t outputRelayStates[3];
        
        inputRelayStates[0] = digitalRead(PIN_RELAY_IN1);
        inputRelayStates[1] = digitalRead(PIN_RELAY_IN2);
        inputRelayStates[2] = digitalRead(PIN_RELAY_IN3);

        outputRelayStates[0] = digitalRead(PIN_RELAY_OUT1);
        outputRelayStates[1] = digitalRead(PIN_RELAY_OUT2);
        outputRelayStates[2] = digitalRead(PIN_RELAY_OUT3);


        // Selected 0, 0, but relay is active!
        if(selected_in == 0 && selected_out == 0){
            if(inputRelayStates[0] + inputRelayStates[1] + inputRelayStates[2] >= 1){
                select(0, 0);
                return 5;
            }
            if(outputRelayStates[0] + outputRelayStates[1] + outputRelayStates[2] >= 1){
                select(0, 0);
                return 5;
            }
        }

        // Impossible
        if ((selected_in == 0 && selected_out != 0) || (selected_in != 0 && selected_out == 0)){
            selected_in = 0;
            selected_out = 0;
            select(0, 0);
            return 3;
        }

        // If the selected relay is not high
        if(selected_in != 0 && selected_out != 0){
            if(inputRelayStates[selected_in-1] != 1){
                select(0, 0);
                return 4;
            }
            if(outputRelayStates[selected_out-1] != 1){
                select(0, 0);
                return 4;
            }
        }


        if (inputRelayStates[0] + inputRelayStates[1] + inputRelayStates[2] > 1){
            select(0, 0);
            return 1;
        }

        if (outputRelayStates[0] + outputRelayStates[1] + outputRelayStates[2] > 1){
            select(0, 0);
            return 1;
        }

        if ((inputRelayStates[0] == HIGH && outputRelayStates[0] == HIGH) ||
            (inputRelayStates[1] == HIGH && outputRelayStates[1] == HIGH) ||
            (inputRelayStates[2] == HIGH && outputRelayStates[2] == HIGH)) {
            select(0, 0);
            return 2;
        }

        return 0;
    }
}

void Relay::panic(){
    while(1) { select(0, 0); }
}