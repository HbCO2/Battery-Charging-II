#include "sensors.h"

Sensors::Sensors(uint8_t cell1_pin, uint8_t cell2_pin, uint8_t cell3_pin,
                 uint8_t current_in_pin, uint8_t current_out_pin)
    : CELL_1_PIN(cell1_pin), CELL_2_PIN(cell2_pin), CELL_3_PIN(cell3_pin),
      CURRENT_IN_PIN(current_in_pin), CURRENT_OUT_PIN(current_out_pin) {
}


// NOTE: Call begin() (e.g., mySensors.begin() or Sensors::begin() for a static instance)
// inside Arduino setup() before attempting to read any sensor values.
void Sensors::begin() {
    pinMode(CELL_1_PIN, INPUT);
    pinMode(CELL_2_PIN, INPUT);
    pinMode(CELL_3_PIN, INPUT);

    pinMode(CURRENT_IN_PIN, INPUT);
    pinMode(CURRENT_OUT_PIN, INPUT);
}

// float Sensors::read_cell_voltage(int cell_number) {
//     float voltage = 0.0;
//     switch (cell_number) {
//         case 1:
//             voltage = analogReadMilliVolts(CELL_1_PIN) * RATIO_R1 / 1000.0;
//             break;
//         case 2:
//             voltage = analogReadMilliVolts(CELL_2_PIN) * RATIO_R2 / 1000.0;
//             break;
//         case 3:
//             voltage = analogReadMilliVolts(CELL_3_PIN) * RATIO_R3 / 1000.0;
//             break;
//         default:
//             voltage = -1.0; // Invalid cell number
//             break;
//     }

//     return voltage;
// }

float Sensors::read_cell_voltage(int cell_number) {
    const uint8_t BAD_SAMPLES = 10;
    const uint8_t SAMPLES = 40;
    const uint8_t TIME_DELAY_US = 3;

    float v1 = 0.0f; 
    float v2 = 0.0f;
    float v3 = 0.0f;

    // float v1t = 0.0f;
    // float v2t = 0.0f;
    // float v3t = 0.0f;

    for(uint8_t i = 0; i < BAD_SAMPLES; i++){
        analogRead(CELL_1_PIN);
        analogRead(CELL_2_PIN);
        analogRead(CELL_3_PIN);
        delayMicroseconds(TIME_DELAY_US);
    }

    for(uint8_t i = 0; i < SAMPLES; i++){
        v1 = v1 + float(analogReadMilliVolts(CELL_1_PIN));
        delayMicroseconds(TIME_DELAY_US);
    }

    for(uint8_t i = 0; i < SAMPLES; i++){
        v2 = v2 + float(analogReadMilliVolts(CELL_2_PIN));
        delayMicroseconds(TIME_DELAY_US);
    }
    
    for(uint8_t i = 0; i < SAMPLES; i++){
        v3 = v3 + float(analogReadMilliVolts(CELL_3_PIN));
        delayMicroseconds(TIME_DELAY_US);
    }
    
    // v1t = v1 / float(SAMPLES);
    // v2t = v2 / float(SAMPLES);
    // v3t = v3 / float(SAMPLES);


    v1 = (v1 * RATIO_R1) / (float(SAMPLES) * 1000.0f);
    v2 = (v2 * RATIO_R2) / (float(SAMPLES) * 1000.0f);
    v3 = (v3 * RATIO_R3) / (float(SAMPLES) * 1000.0f);

    if(v2 < 0.0f) v2 = 0.0f;
    if(v3 < 0.0f) v3 = 0.0f;

    // 2) Convert nodes to individual cell voltages by subtraction
    switch (cell_number) {
        case 1: return v1;            // V1
        case 2: return (v2 - v1);       // V2
        case 3: return (v3 - v2);       // V3
        default: return -1.0f;        // invalid cell number
    }
}

float Sensors::read_current_in() {
    const uint8_t BAD_SAMPLES= 10;
    const uint8_t SAMPLES = 40;
    const uint8_t TIME_DELAY_US = 5;

    float current = 0.0f;

    for(uint8_t i = 0; i < BAD_SAMPLES; i++){
        analogRead(CURRENT_IN_PIN);
        delayMicroseconds(TIME_DELAY_US);
    }

    for(uint8_t i = 0; i < SAMPLES; i++){
        current = current + analogReadMilliVolts(CURRENT_IN_PIN) / float(SAMPLES);
    }

    current = current / 1000.0f;
    current = current - ACS712_IN_ZERO_VOLTAGE;
    current = current / ACS712_SENSITIVITY;
    return current;
}

float Sensors::read_current_out() {
    const uint8_t BAD_SAMPLES= 10;
    const uint8_t SAMPLES = 40;
    const uint8_t TIME_DELAY_US = 5;

    float current = 0.0f;

    for(uint8_t i = 0; i < BAD_SAMPLES; i++){
        analogRead(CURRENT_OUT_PIN);
        delayMicroseconds(TIME_DELAY_US);
    }

    for(uint8_t i = 0; i < SAMPLES; i++){
        current = current + analogReadMilliVolts(CURRENT_OUT_PIN) / float(SAMPLES);
    }

    current = current / 1000.0f;
    current = current - ACS712_OUT_ZERO_VOLTAGE;
    current = current / ACS712_SENSITIVITY;
    return current;
}

// Run this in setup(), because it is blocking
void Sensors::calibrate_acs_712() {
    delay(1000); // allow acs to heat up

    const uint8_t BAD_SAMPLES = 20;
    const uint8_t SAMPLES = 100;
    const uint8_t TIME_DELAY_US = 10;

    // IN
    for(uint8_t i = 0; i < BAD_SAMPLES; i++){
        analogRead(CURRENT_IN_PIN);
        delayMicroseconds(TIME_DELAY_US);
    }

    for(uint8_t i = 0; i < SAMPLES; i++){
        ACS712_IN_ZERO_VOLTAGE = ACS712_IN_ZERO_VOLTAGE + (analogReadMilliVolts(CURRENT_IN_PIN) / float(SAMPLES));
        delayMicroseconds(TIME_DELAY_US);
    }

    // OUT
    for(uint8_t i = 0; i < BAD_SAMPLES; i++){
        analogRead(CURRENT_OUT_PIN);
        delayMicroseconds(TIME_DELAY_US);
    }

    for(uint8_t i = 0; i < SAMPLES; i++){
        ACS712_OUT_ZERO_VOLTAGE = ACS712_OUT_ZERO_VOLTAGE + (analogReadMilliVolts(CURRENT_OUT_PIN) / float(SAMPLES));
        delayMicroseconds(TIME_DELAY_US);
    }

    // Finalize
    ACS712_IN_ZERO_VOLTAGE = ACS712_IN_ZERO_VOLTAGE / 1000.0f;
    ACS712_OUT_ZERO_VOLTAGE = ACS712_OUT_ZERO_VOLTAGE / 1000.0f;
}

float Sensors::ocv_to_soc(float ocv) {
    // Linear interpolation
    if (ocv <= ocv_values[0]) {
        return soc_values[0];
    }
    if (ocv >= ocv_values[10]) {
        return soc_values[10];
    }

    for (int i = 0; i < 10; ++i) {
        if (ocv >= ocv_values[i] && ocv < ocv_values[i + 1]) {
            float slope = (soc_values[i + 1] - soc_values[i]) / (ocv_values[i + 1] - ocv_values[i]);
            return soc_values[i] + slope * (ocv - ocv_values[i]);
        }
    }

    return -1.0f;
}