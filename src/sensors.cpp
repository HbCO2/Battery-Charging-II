#include "sensors.h"
#include <algorithm>

Sensors::Sensors(uint8_t cell1_pin, uint8_t cell2_pin, uint8_t cell3_pin,
                 uint8_t current_in_pin, uint8_t current_out_pin)
  : CELL_1_PIN(cell1_pin), CELL_2_PIN(cell2_pin), CELL_3_PIN(cell3_pin),
    CURRENT_IN_PIN(current_in_pin), CURRENT_OUT_PIN(current_out_pin)
{
  ch_cell1.pin = CELL_1_PIN;
  ch_cell2.pin = CELL_2_PIN;
  ch_cell3.pin = CELL_3_PIN;
  ch_in.pin    = CURRENT_IN_PIN;
  ch_out.pin   = CURRENT_OUT_PIN;
}

void Sensors::begin() {
  pinMode(CELL_1_PIN, INPUT);
  pinMode(CELL_2_PIN, INPUT);
  pinMode(CELL_3_PIN, INPUT);
  pinMode(CURRENT_IN_PIN, INPUT);
  pinMode(CURRENT_OUT_PIN, INPUT);

  // Put all channels in the wide/linear range
  analogReadResolution(12);
  analogSetPinAttenuation(CELL_1_PIN,   ADC_11db);
  analogSetPinAttenuation(CELL_2_PIN,   ADC_11db);
  analogSetPinAttenuation(CELL_3_PIN,   ADC_11db);
  analogSetPinAttenuation(CURRENT_IN_PIN,  ADC_11db);
  analogSetPinAttenuation(CURRENT_OUT_PIN, ADC_11db);

  // Initialize per-channel 1-second windows
  uint64_t t0 = millis();
  ch_cell1.sec_t0_ms = ch_cell2.sec_t0_ms = ch_cell3.sec_t0_ms =
  ch_in.sec_t0_ms    = ch_out.sec_t0_ms    = t0;

  last_tick_ms = millis();
  sched_idx = 0;
}

// -------- sampling primitive: DISCARD + OSR, all in mV --------
float Sensors::sampleBlockMilliVolts(uint8_t pin) {
  for (uint8_t i=0; i<DISCARD; ++i) {
    (void)analogRead(pin);
    delayMicroseconds(GAP_US);
  }
  uint32_t sum = 0;
  for (uint8_t i=0; i<OSR; ++i) {
    sum += (uint32_t)analogReadMilliVolts(pin);
    delayMicroseconds(GAP_US);
  }
  return float(sum) / float(OSR); // mV average for this block
}

// -------- run one channel’s filter chain and publish when 1 s elapsed --------
void Sensors::updateChannel(Chan& c, bool isCurrent, bool isIn) {
  if (!c.enabled) return;

  float blk_mV = sampleBlockMilliVolts(c.pin);

  // median-of-3 over block stream
  float med_mV = blk_mV;
  if (c.have1 && c.have2) {
    med_mV = median3(c.prev2_mV, c.prev1_mV, blk_mV);
  }
  c.prev2_mV = c.prev1_mV; c.prev1_mV = blk_mV;
  c.have2 = c.have1; c.have1 = true;

  // EMA
  if (!c.ema_init) { c.ema_mV = med_mV; c.ema_init = true; }
  else             { c.ema_mV = EMA_A*med_mV + (1.0f-EMA_A)*c.ema_mV; }

  // 1-second accumulation (of EMA’d mV)
  c.sec_sum += c.ema_mV; c.sec_cnt += 1;

  if ((millis() - c.sec_t0_ms) >= 1000 && c.sec_cnt > 0) {
    c.published_mV = float(c.sec_sum / double(c.sec_cnt)); // 1 s publish in mV
    c.sec_sum = 0; c.sec_cnt = 0; c.sec_t0_ms = millis();

    if (!isCurrent) {
      // Scale divider nodes to real volts
      if (&c == &ch_cell1) node1_V = (c.published_mV * RATIO_R1) / 1000.0f;
      if (&c == &ch_cell2) node2_V = (c.published_mV * RATIO_R2) / 1000.0f;
      if (&c == &ch_cell3) node3_V = (c.published_mV * RATIO_R3) / 1000.0f;
      // Recompute per-cell from nodes
      recomputeCells();
    } else {
      // Convert ACS712 mV → amperes using learned zeroes and 0.185 V/A
      float volts = c.published_mV / 1000.0f;
      float I_A = (volts - (isIn ? ACS712_IN_ZERO_VOLTAGE : ACS712_OUT_ZERO_VOLTAGE)) / ACS712_SENSITIVITY;
      if (isIn)  cin_A  = I_A;
      else       cout_A = I_A;
    }
  }
}

void Sensors::recomputeCells() {
  cell1_V = node1_V;
  cell2_V = node2_V - node1_V;
  cell3_V = node3_V - node2_V;
  if (cell2_V < 0) cell2_V = 0;
  if (cell3_V < 0) cell3_V = 0;
}

// -------- public: call from loop() --------
void Sensors::loop_reading(bool readCurrent) {
  // 10 ms scheduler (non-blocking outside of the chosen channel’s block read)
  if ((now - last_tick_ms) < 10) return;
  last_tick_ms += 10;

  // Enable/disable current channels per call
  ch_in.enabled  = readCurrent;
  ch_out.enabled = readCurrent;

  // Build a small schedule array of the channels that are enabled *now*
  Chan* sched[5];
  int n = 0;
  sched[n++] = &ch_cell1;
  sched[n++] = &ch_cell2;
  sched[n++] = &ch_cell3;
  if (readCurrent) { sched[n++] = &ch_in; sched[n++] = &ch_out; }

  if (n == 0) return;

  // Round-robin one channel per 10 ms tick
  if (sched_idx >= n) sched_idx = 0;
  Chan* c = sched[sched_idx++];

  bool isCurrent = (c == &ch_in) || (c == &ch_out);
  bool isIn      = (c == &ch_in);
  updateChannel(*c, isCurrent, isIn);
}

// -------- getters (last 1-second published values) --------
float Sensors::get_voltage(uint8_t cellNumber) const {
  switch (cellNumber) {
    case 1: return cell1_V;
    case 2: return cell2_V;
    case 3: return cell3_V;
    default: return -1.0f;
  }
}
float Sensors::get_current_in()  const { return cin_A;  }
float Sensors::get_current_out() const { return cout_A; }

// -------- your existing helpers (unchanged) --------
void Sensors::calibrate_acs_712() {
  delay(1000); // allow ACS to heat up
  Serial.println("calibrating");
  const uint8_t BAD_SAMPLES = 20;
  const uint8_t SAMPLES = 100;
  const uint8_t TIME_DELAY_US = 10;

  // IN zero
  for (uint8_t i=0; i<BAD_SAMPLES; ++i) { analogRead(CURRENT_IN_PIN);  delayMicroseconds(TIME_DELAY_US); }
  for (uint8_t i=0; i<SAMPLES;     ++i) { ACS712_IN_ZERO_VOLTAGE  += analogReadMilliVolts(CURRENT_IN_PIN)  / float(SAMPLES);
                                          delayMicroseconds(TIME_DELAY_US); }
  // OUT zero
  for (uint8_t i=0; i<BAD_SAMPLES; ++i) { analogRead(CURRENT_OUT_PIN); delayMicroseconds(TIME_DELAY_US); }
  for (uint8_t i=0; i<SAMPLES;     ++i) { ACS712_OUT_ZERO_VOLTAGE += analogReadMilliVolts(CURRENT_OUT_PIN) / float(SAMPLES);
                                          delayMicroseconds(TIME_DELAY_US); }

  ACS712_IN_ZERO_VOLTAGE  /= 1000.0f;  // mV → V
  ACS712_OUT_ZERO_VOLTAGE /= 1000.0f;
}

float Sensors::ocv_to_soc(float ocv) {
  if (ocv <= ocv_values[0])   return soc_values[0];
  if (ocv >= ocv_values[10])  return soc_values[10];
  for (int i=0; i<10; ++i) {
    if (ocv >= ocv_values[i] && ocv < ocv_values[i+1]) {
      float slope = (soc_values[i+1]-soc_values[i])/(ocv_values[i+1]-ocv_values[i]);
      return soc_values[i] + slope*(ocv - ocv_values[i]);
    }
  }
  return -1.0f;
}
