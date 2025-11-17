/* Sensors code
Contains:
3 Resistor Voltage Dividers for each battery
2 ACS712 for current sensing at input and output wired in inverse to achieve <2.5V
*/

#pragma once
#include <Arduino.h>

extern uint64_t now; // millis(), ran in main loop().

class Sensors {
    public:
    Sensors(uint8_t cell1_pin, uint8_t cell2_pin, uint8_t cell3_pin,
            uint8_t current_in_pin, uint8_t current_out_pin);
    void begin();
    float read_cell_voltage(int cell_number); // 1, 2, or 3
    float read_current_in();
    float read_current_out();
    void calibrate_acs_712();
    float ocv_to_soc(float ocv); 

    private:
    uint8_t CELL_1_PIN;
    uint8_t CELL_2_PIN;
    uint8_t CELL_3_PIN;
    uint8_t CURRENT_IN_PIN;
    uint8_t CURRENT_OUT_PIN;

    // Calibration constants DONT FORGET TO MEASURE THE ACTUAL RESISTOR VALUES
    // Cell 1 R1 R2 - 10K and 3.9K
    // Cell 2 R3 R4 - 10K and 18K
    // Cell 3 R5 R6 - 10K and 33K
    // static constexpr float R1 = 9590.0; static constexpr float R2 = 3815.0;
    // static constexpr float R3 = 9610.0; static constexpr float R4 = 17270.0;
    // static constexpr float R5 = 9360.0; static constexpr float R6 = 28040.0;
    // static constexpr float RATIO_R1 = (R1 + R2) / R2;
    // static constexpr float RATIO_R2 = (R3 + R4) / R4;
    // static constexpr float RATIO_R3 = (R5 + R6) / R6;
    static constexpr float RATIO_R1 = 1.39032749428789;
    static constexpr float RATIO_R2 = 2.75170189896095;
    static constexpr float RATIO_R3 = 4.29315476190476;
    const float ACS712_SENSITIVITY = 0.185; // V/A for ACS712 5A
    float ACS712_IN_ZERO_VOLTAGE = 0.0f;
    float ACS712_OUT_ZERO_VOLTAGE = 0.0f;
    const float ocv_values[11] = {
        3.05, 3.66, 3.72, 3.76, 3.79, 3.83, 3.88, 3.94, 4.01, 4.09, 4.18 };
    const float soc_values[11] = {
        0,    10,   20,   30,   40,   50,   60,   70,   80,   90,   100  };
};
