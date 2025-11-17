/* Sensors code
Contains:
3 Resistor Voltage Dividers for each battery
2 ACS712 for current sensing at input and output wired in inverse to achieve <2.5V
*/
#pragma once
#include <Arduino.h>

extern uint64_t now; // millis(), ran in main loop().
extern bool balance_state;
extern uint8_t balance_in_num;
extern uint8_t balance_out_num;


class Sensors {
  public:
    Sensors(uint8_t cell1_pin, uint8_t cell2_pin, uint8_t cell3_pin,
            uint8_t current_in_pin, uint8_t current_out_pin);

    void begin();
    void calibrate_acs_712();
    float ocv_to_soc(float ocv);

    float R_IN = 0.0f;
    float R_OUT = 0.0f;

    
    float ACS712_IN_ZERO_VOLTAGE  = 0.0f;    // set in calibrate_acs_712()
    float ACS712_OUT_ZERO_VOLTAGE = 0.0f;    // set in calibrate_acs_712()
    
    float RATIO_R1 = 1.39032749428789f;
    float RATIO_R2 = 2.75170189896095f;
    float RATIO_R3 = 4.29315476190476f;

    float WIRE_RES_0 = 50.0f;
    float WIRE_RES_1 = 50.0f;
    float WIRE_RES_2 = 50.0f;
    float WIRE_RES_3 = 50.0f;

    float BAT_RES_1 = 50.0f;
    float BAT_RES_2 = 50.0f;
    float BAT_RES_3 = 50.0f;

    // ---- New continuous sampler API ----
    void  loop_reading(bool readCurrent);        // call from loop()
    float get_voltage(uint8_t cellNumber) const; // 1,2,3 -> volts
    float get_current_in()  const;               // amperes
    float get_current_out() const;               // amperes

  private:
    // --- pins ---
    uint8_t CELL_1_PIN;
    uint8_t CELL_2_PIN;
    uint8_t CELL_3_PIN;
    uint8_t CURRENT_IN_PIN;
    uint8_t CURRENT_OUT_PIN;


    // --- ACS712 (5A) ---
    const float ACS712_SENSITIVITY = 0.185f; // V/A

    // --- OCV↔SoC table (unchanged) ---
    const float ocv_values[11] = {3.05,3.66,3.72,3.76,3.79,3.83,3.88,3.94,4.01,4.09,4.18};
    const float soc_values[11] = {0,10,20,30,40,50,60,70,80,90,100};

    // ---------- Filtering/oversampling constants ----------
    static constexpr uint8_t  DISCARD = 12;     // throw-away samples after a channel switch
    static constexpr uint8_t  OSR     = 48;     // oversampling factor per block
    static constexpr uint16_t GAP_US  = 150;    // delay between samples
    static constexpr float    EMA_A   = 0.15f;  // EMA alpha

    // ---------- Per-channel filter state ----------
    struct Chan {
      uint8_t  pin;
      // block history for median-of-3 (in mV)
      float    prev1_mV = 0, prev2_mV = 0;
      bool     have1 = false, have2 = false;
      // EMA state (in mV)
      float    ema_mV = 0; bool ema_init = false;
      // 1-second accumulator (in mV of EMA’d blocks)
      double   sec_sum = 0; uint32_t sec_cnt = 0; uint64_t sec_t0_ms = 0;
      // last published value (in mV)
      float    published_mV = 0;
      // whether sampler should run for this channel
      bool     enabled = true;
    };

    Chan ch_cell1, ch_cell2, ch_cell3, ch_in, ch_out;

    // ---------- Scheduler ----------
    uint64_t last_tick_ms = 0;
    uint8_t  sched_idx    = 0; // round-robin over enabled channels

    // ---------- Derived results ----------
    float node1_V = 0, node2_V = 0, node3_V = 0; // scaled nodes (volts @ 1s,2s,3s taps)
    float cell1_V = 0, cell2_V = 0, cell3_V = 0; // individual cells (volts)
    float cin_A   = 0, cout_A  = 0;              // currents (amperes)

    // ---------- Helpers ----------
    static inline float median3(float a, float b, float c) {
      if (a > b) { float t=a; a=b; b=t; }
      if (b > c) { float t=b; b=c; c=t; }
      if (a > b) { float t=a; a=b; b=t; }
      return b;
    }
    float   sampleBlockMilliVolts(uint8_t pin);         // DISCARD + OSR on one channel
    void    updateChannel(Chan& c, bool isCurrent, bool isIn); // run filters + publish
    void    recomputeCells();                            // from node1/2/3 -> cell1/2/3
};
