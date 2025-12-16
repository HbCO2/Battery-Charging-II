#include <Arduino.h>
#include "display.h"
#include "relay.h"
#include "sensors.h"
#include "buttons.h"
#include "boot_logo.cpp"
#include <Preferences.h>


// Test codes
#include "test_ACS712.h"
#include "test_buttons.h"
#include "test_relays.h"

// Defines
#define PIN_CELL_1 36 //VP
#define PIN_CELL_2 39 //VN
#define PIN_CELL_3 34

#define PIN_ACS712_IN 35
#define PIN_ACS712_OUT 32

#define PIN_RELAY_OUT1 33 //K1
#define PIN_RELAY_OUT2 26 //K2
#define PIN_RELAY_OUT3 14 //K3

#define PIN_RELAY_IN1 25 //K4
#define PIN_RELAY_IN2 27 //K5
#define PIN_RELAY_IN3 13 //K6

#define PIN_BUTTON_ADD  23 //                            BUTTONS
#define PIN_BUTTON_SUB  18 //             23(ADD)                      17(UP)
#define PIN_BUTTON_UP   17 //
#define PIN_BUTTON_DOWN 4  //       19(BACK)                                  16(OK)
#define PIN_BUTTON_OK   16 //
#define PIN_BUTTON_BACK 19 //             18(SUB)                      4(DOWN)



// Sensors class
Sensors sensors(PIN_CELL_1, PIN_CELL_2, PIN_CELL_3, PIN_ACS712_IN, PIN_ACS712_OUT);

// Relay class
Relay relay(PIN_RELAY_IN1, PIN_RELAY_IN2, PIN_RELAY_IN3,
            PIN_RELAY_OUT1, PIN_RELAY_OUT2, PIN_RELAY_OUT3);

// Button class
Buttons buttons(PIN_BUTTON_ADD, PIN_BUTTON_SUB, 
                PIN_BUTTON_UP, PIN_BUTTON_DOWN, 
                PIN_BUTTON_OK, PIN_BUTTON_BACK);



// Other variables
enum STATES {
  STATE_INIT,
  STATE_MEASURE,
  STATE_BALANCE,
  STATE_SETTINGS,
  STATE_TEST,
};

STATES state = STATE_INIT;

uint64_t now = 0; // Millis()
uint64_t time_last_buttons_poll = 0;
uint64_t time_last_measure = 0;
uint64_t time_last_display_update = 0;
bool display_force_update = 0;
const uint64_t TIME_SETTLE = 7000;
const uint8_t SETTLE_BAD = 3;
uint64_t time_settle_start = 0;


bool settle_state = 0;
float v_in_pra_settle = 0.0f;
float v_in_post_settle = 0.0f;
float v_out_pra_settle = 0.0f;
float v_out_post_settle = 0.0f;

uint8_t n_sample = 0;
float v_in_settle_array[10];
float i_in_settle_array[10];
float v_out_settle_array[10];
float i_out_settle_array[10];

const uint16_t settings_offset_y = 10;
const uint16_t settings_offset_y_fit = settings_offset_y - 1;
const uint16_t settings_cursor_y[] = {
  settings_offset_y_fit, settings_offset_y_fit+10,
  settings_offset_y_fit+20, settings_offset_y_fit+30,
  settings_offset_y_fit+40};
uint16_t settings_cursor = 0;
uint16_t settings_page = 0;
float acs_in, acs_out, ratio1, ratio2, ratio3, wire0, wire1, wire2, wire3, bat1, bat2, bat3; 
bool has_calibrated = 1;

Preferences pref;

const uint16_t TIME_BUTTONS_POLL = 3;
const uint16_t TIME_MEASURE = 1000;
const uint16_t TIME_DISPLAY_UPDATE = 1000;

// Animations
uint64_t time_anim_battery_11_18_1 = 0;
uint64_t time_anim_battery_11_18_2 = 0;
uint64_t time_anim_battery_11_18_3 = 0;

// Battery and balancing
struct BATTERY{
  float voltage_V;
  //float current_A;
  //float power_W;

  float SoC_percent;
  float coulomb_count;
};

BATTERY bat_1 = { 0.0, 0.0, 0.0 };
BATTERY bat_2 = { 0.0, 0.0, 0.0 };
BATTERY bat_3 = { 0.0, 0.0, 0.0 };
const float BALANCE_LOW_VOLTAGE = 2.5f;
const float BALANCE_deltaV_START = 0.1f;
const float BALANCE_deltaV_STOP = 0.02f;
const float BALANCE_deltaV_CHANGE = 0.2f;

bool balance_state = 0;
uint8_t balance_in_num = 0;
uint8_t balance_out_num = 0;
float current_mA_in = 0.0f;
float current_mA_out = 0.0f;
float mAh_in = 0.0f;
float mAh_out = 0.0f;
float w_in = 0.0f;
float w_out = 0.0f;
float deltaV = 0.0f;

float efficiency;


// LPS, remove in final
uint32_t lps = 0;
uint32_t lps_last = 0;
uint64_t time_last_lps;

// Function Prototypes
uint8_t logic_findHighestVoltageBattery();
uint8_t logic_findLowestVoltageBattery();



void setup() {
  //Serial.begin(115200);
  pref.begin("batchII",false);

  // 1. Display n boot logo
  setup_display();
  display.setContrast(1);
  display.clearDisplay();

  display.drawBitmap(0, 0, epd_bitmap_boot_logo, 128, 64, SH110X_WHITE);
  display.setCursor(65, 0);
  display.print("Booting...");
  display.display();
  delay(100);

  // 2. Relay
  display.setCursor(65, 0 + 8);
  display.print("Relays  ");
  display.display();
  delay(50);
  if(relay.begin() == 0) {
    display.print("OK");
  }
  relay.select(0, 0);
  display.display();
  delay(100);

  // 3. Sensors
  display.setCursor(65, 0 + 16);
  display.print("Sensors ");
  display.display();
  sensors.begin();
  //sensors.calibrate_acs_712();

  delay(50);
  display.print("OK");
  display.display();
  delay(100);

  // 4. Buttons
  display.setCursor(65, 0 + 24);
  display.print("Buttons "); 
  display.display();
  buttons.begin();
  delay(50);
  display.print("OK");
  display.display();
  delay(100);

  // 5. Ending
  display.setCursor(65, 0 + 32);
  display.print("----------");
  display.setCursor(65, 0 + 40);
  display.print("Init done!");
  display.display();


  /* Comment this line on first startup, then uncomment it for 2nd upload */
  acs_in = pref.getFloat("acs_in");     sensors.ACS712_IN_ZERO_VOLTAGE = pref.getFloat("acs_in");
  acs_out = pref.getFloat("acs_out");   sensors.ACS712_OUT_ZERO_VOLTAGE = pref.getFloat("acs_out");
  ratio1 = pref.getFloat("RATIO_R1");   sensors.RATIO_R1 = pref.getFloat("RATIO_R1");
  ratio2 = pref.getFloat("RATIO_R2");   sensors.RATIO_R2 = pref.getFloat("RATIO_R2");
  ratio3 = pref.getFloat("RATIO_R3");   sensors.RATIO_R3 = pref.getFloat("RATIO_R3");
  wire0 = pref.getFloat("WIRE_RES_0");  sensors.WIRE_RES_0 = pref.getFloat("WIRE_RES_0");
  wire1 = pref.getFloat("WIRE_RES_1");  sensors.WIRE_RES_1 = pref.getFloat("WIRE_RES_1");
  wire2 = pref.getFloat("WIRE_RES_2");  sensors.WIRE_RES_2= pref.getFloat("WIRE_RES_2");
  wire3 = pref.getFloat("WIRE_RES_3");  sensors.WIRE_RES_3 = pref.getFloat("WIRE_RES_3");
  bat1 = pref.getFloat("BAT_RES_1");    sensors.BAT_RES_1 = pref.getFloat("BAT_RES_1");              
  bat2 = pref.getFloat("BAT_RES_2");    sensors.BAT_RES_2 = pref.getFloat("BAT_RES_2");
  bat3 = pref.getFloat("BAT_RES_3");    sensors.BAT_RES_3 = pref.getFloat("BAT_RES_3");


 
  /* Uncomment this line and comment the line above for first startup, then comment it for 2nd upload */
  /* This code is to send variables to the flash memory, without it, measurement wont work*/
  // pref.putFloat("acs_in", sensors.ACS712_IN_ZERO_VOLTAGE);
  // pref.putFloat("acs_out", sensors.ACS712_OUT_ZERO_VOLTAGE);
  // pref.putFloat("RATIO_R1", sensors.RATIO_R1);
  // pref.putFloat("RATIO_R2", sensors.RATIO_R2);
  // pref.putFloat("RATIO_R3", sensors.RATIO_R3);
  // pref.putFloat("WIRE_RES_0", sensors.WIRE_RES_0);
  // pref.putFloat("WIRE_RES_1", sensors.WIRE_RES_1);
  // pref.putFloat("WIRE_RES_2", sensors.WIRE_RES_2);
  // pref.putFloat("WIRE_RES_3", sensors.WIRE_RES_3);
  // pref.putFloat("BAT_RES_1", sensors.BAT_RES_1);
  // pref.putFloat("BAT_RES_2", sensors.BAT_RES_2);
  // pref.putFloat("BAT_RES_3", sensors.BAT_RES_3);
  // Serial.println("pref saved!");
  // Serial.println(pref.getFloat("acs_in", 0.0f));

  delay(500);

  /*Uncomment any one of the line to run a test*/
  //test_ACS712(PIN_ACS712_IN, PIN_ACS712_OUT);
  //test_buttons(PIN_BUTTON_ADD, PIN_BUTTON_SUB, PIN_BUTTON_UP, PIN_BUTTON_DOWN, PIN_BUTTON_OK, PIN_BUTTON_BACK);
  //test_relays(PIN_RELAY_IN1, PIN_RELAY_IN2, PIN_RELAY_IN3, PIN_RELAY_OUT1, PIN_RELAY_OUT2, PIN_RELAY_OUT3);

  
}

void loop() {
  now = millis();

  // relay check
    int error = relay.loop_relay(now);
    if(error > 0){
      relay.select(0, 0);
      display.clearDisplay();
      display.setTextSize(2);
      display.setCursor(0, 0);
      if(error == 1) {display.println("ERROR"); display.println("> 1 I/O HIGH");}
      if(error == 2) {display.println("ERROR"); display.println("IN = OUT");}
      display.println("TURN OFF!");
      display.display();
      while(1){ relay.select(0, 0); }
    }



  sensors.loop_reading(balance_state);
  
  // Button check
  if(now - time_last_buttons_poll >= TIME_BUTTONS_POLL){
    time_last_buttons_poll = now;
    buttons.loop();
  }


  // lps
  // if(now - time_last_lps >= 1000){
  //   lps_last = lps;
  //   lps = 0;

  //   time_last_lps = now;
  // }
  // else{
  //   lps = lps + 1;
  // }
  

  // Measure logic, quite blocking
  if(now - time_last_measure >= TIME_MEASURE){
    uint16_t time_elapsed = now - time_last_measure; //16 because surely it won't be that long
    time_last_measure = now;

    // -----------------------------------------------------------------------------------

    bat_1.voltage_V = sensors.get_voltage(1);
    bat_2.voltage_V = sensors.get_voltage(2);
    bat_3.voltage_V = sensors.get_voltage(3);

    bat_1.SoC_percent = sensors.ocv_to_soc(bat_1.voltage_V);
    bat_2.SoC_percent = sensors.ocv_to_soc(bat_2.voltage_V);
    bat_3.SoC_percent = sensors.ocv_to_soc(bat_3.voltage_V);
    
    // -----------------------------------------------------------------------------------

    if(state == STATE_MEASURE){
      uint8_t highest_v_num = logic_findHighestVoltageBattery();
      uint8_t lowest_v_num = logic_findLowestVoltageBattery();

      float highest_v = 0.0f;
      if(highest_v_num == 1) highest_v = bat_1.voltage_V;
      if(highest_v_num == 2) highest_v = bat_2.voltage_V;
      if(highest_v_num == 3) highest_v = bat_3.voltage_V;

      float lowest_v = 0.0f;
      if(lowest_v_num == 1) lowest_v = bat_1.voltage_V;
      if(lowest_v_num == 2) lowest_v = bat_2.voltage_V;
      if(lowest_v_num == 3) lowest_v = bat_3.voltage_V;

      deltaV = highest_v - lowest_v;

      if(deltaV >= BALANCE_deltaV_START){
        n_sample = 0;
        time_settle_start = now;
        settle_state = 0;
        v_in_pra_settle = lowest_v;
        v_out_pra_settle = highest_v;

        sensors.R_IN = 0.0f;
        sensors.R_OUT = 0.0f;

        // Reset values
        mAh_in = 0.0f;
        mAh_out = 0.0f;

        // Start balancing
        balance_out_num = highest_v_num;
        balance_in_num = lowest_v_num;
        relay.select(balance_in_num, balance_out_num);
        state = STATE_BALANCE;
        balance_state = 1;
        display_force_update = 1;
      }
    }



    if(state == STATE_BALANCE){

      // Voltage
      float out_v = 0.0f;
      if(balance_out_num == 1) out_v = bat_1.voltage_V;
      if(balance_out_num == 2) out_v = bat_2.voltage_V;
      if(balance_out_num == 3) out_v = bat_3.voltage_V;

      float in_v = 0.0f;
      if(balance_in_num == 1) in_v = bat_1.voltage_V;
      if(balance_in_num == 2) in_v = bat_2.voltage_V;
      if(balance_in_num == 3) in_v = bat_3.voltage_V;

      // Current
      if(balance_in_num == 1) current_mA_in = sensors.get_current_in() * 1000.0f;
      if(balance_in_num == 2) current_mA_in = sensors.get_current_in() * 1000.0f;
      if(balance_in_num == 3) current_mA_in = sensors.get_current_in() * 1000.0f;

      if(balance_out_num == 1) current_mA_out = sensors.get_current_out() * 1000.0f;
      if(balance_out_num == 2) current_mA_out = sensors.get_current_out() * 1000.0f;
      if(balance_out_num == 3) current_mA_out = sensors.get_current_out() * 1000.0f;

      // v fix
      out_v = out_v + (sensors.R_OUT*current_mA_out /1000.0f);
      in_v = in_v + (sensors.R_IN*current_mA_in / 1000.0f); 

      // mAH
      mAh_in = mAh_in + (current_mA_in * ((float)time_elapsed / 3600000.0f));
      mAh_out = mAh_out + (current_mA_out * ((float)time_elapsed / 3600000.0f));

      // W
      w_in = in_v * (fabsf(current_mA_in) / 1000.0f);
      w_out = out_v * (fabsf(current_mA_out) / 1000.0f);

      // Efficiency
      if(w_out > 0.0f) efficiency = (w_in / w_out) * 100.0f;
      else             efficiency = 0.0f;
      if(efficiency >= 100.0f) efficiency = 100.0f;

      if(!settle_state){
        if(now - time_settle_start >= TIME_SETTLE){
          settle_state = 1;
          float v_in_total = 0.0f;
          float v_out_total = 0.0f;
          float i_in_total = 0.0f;
          float i_out_total = 0.0f;

          for(int i=SETTLE_BAD; i <= n_sample; i++){
              v_in_total = v_in_total + v_in_settle_array[i];
              v_out_total = v_out_total + v_out_settle_array[i];
              i_in_total = i_in_total + i_in_settle_array[i];
              i_out_total = i_out_total + i_out_settle_array[i];
          }

          v_in_post_settle = v_in_total / float(n_sample - SETTLE_BAD);
          v_out_post_settle = v_out_total / float(n_sample - SETTLE_BAD);
          i_in_total = i_in_total / float(n_sample - SETTLE_BAD);
          i_out_total = i_out_total / float(n_sample - SETTLE_BAD);
          

          sensors.R_IN = ((v_in_post_settle - v_in_pra_settle)/i_in_total) * 1000.0f; //ohm
          sensors.R_OUT = ((v_out_post_settle - v_out_pra_settle)/i_out_total) * 1000.0f; //ohm
        }
        else{
          v_in_settle_array[n_sample] = in_v;
          v_out_settle_array[n_sample] = out_v;
          i_in_settle_array[n_sample] = fabsf(current_mA_in);
          i_out_settle_array[n_sample] = fabsf(current_mA_out);
          
          n_sample++;
        }
      }
      else{

      }

      // Check to stop balancing
      float bal_deltaV = out_v - in_v;

      if(bal_deltaV <= BALANCE_deltaV_STOP && settle_state){
        
        sensors.R_IN = 0.0f;
        sensors.R_OUT = 0.0f;

        balance_in_num = 0;
        balance_out_num = 0;
        relay.select(balance_in_num, balance_out_num);
        state = STATE_MEASURE;
        balance_state = 0;
        display_force_update = 1;
      }

      // Check to change balancing
      uint8_t new_highest_v_num = logic_findHighestVoltageBattery();
      uint8_t new_lowest_v_num = logic_findLowestVoltageBattery();
      float new_highest_v = 0.0f;
      if(new_highest_v_num == 1) new_highest_v = bat_1.voltage_V;
      if(new_highest_v_num == 2) new_highest_v = bat_2.voltage_V;
      if(new_highest_v_num == 3) new_highest_v = bat_3.voltage_V;

      float new_lowest_v = 0.0f;
      if(new_lowest_v_num == 1) new_lowest_v = bat_1.voltage_V;
      if(new_lowest_v_num == 2) new_lowest_v = bat_2.voltage_V;
      if(new_lowest_v_num == 3) new_lowest_v = bat_3.voltage_V;

      float new_deltaV = new_highest_v - new_lowest_v;
      if(new_deltaV - bal_deltaV >= BALANCE_deltaV_CHANGE && settle_state){
        // Reset values
        mAh_in = 0.0f;
        mAh_out = 0.0f;

        // Change balancing
        balance_out_num = new_highest_v_num;
        balance_in_num = new_lowest_v_num;
        relay.select(balance_in_num, balance_out_num);
        display_force_update = 1;
      }
  }
}


  switch (state) {
    case STATE_INIT:
      // Animation
      anim_battery_11_18();

      if(now - time_last_display_update >= TIME_DISPLAY_UPDATE || display_force_update){
        if(display_force_update) display_force_update = 0;
        time_last_display_update = now;
        display.clearDisplay();

        // Title
        display.setCursor(0, 0);
        display_print_middle("Balancer Ready!");

        // Redraw anim
        anim_battery_11_18(true);

        // BATTERY 1
        display.setCursor(0 +7 +12, 31);
        display.print("1");

        display.setCursor(0 +7, 41);
        display.print(bat_1.voltage_V, 2);
        display.setCursor(0 + 4*6 +7, 41);
        display.print("V");

        display.setCursor(0 +7, 49);
        display.print(bat_1.SoC_percent, 0);
        display.setCursor(0 + 4*6 +7, 49);
        display.print("%");

        // BATTERY 2
        display.setCursor(41 +7 +12, 31);
        display.print("2");

        display.setCursor(41 +7, 41);
        display.print(bat_2.voltage_V, 2);
        display.setCursor(41 + 4*6 +7, 41);
        display.print("V");

        display.setCursor(41 +7, 49);
        display.print(bat_2.SoC_percent, 0);
        display.setCursor(41 + 4*6 +7, 49);
        display.print("%");
        
        // BATTERY 3
        display.setCursor(83 +7 +12, 31);
        display.print("3");

        display.setCursor(83 +7, 41);
        display.print(bat_3.voltage_V, 2);
        display.setCursor(83 + 4*6 +7, 41);
        display.print("V");

        display.setCursor(83 +7, 49);
        display.print(bat_3.SoC_percent, 0);
        display.setCursor(83 + 4*6 +7, 49);
        display.print("%");

        // //test
        // display.setCursor(0, 57);
        // display.print(lps_last);


        display.display();
      }

      if(buttons.event_check(BUTTON_BACK) == 2){
        display_force_update = 1;
        state = STATE_SETTINGS;
      }

      if(buttons.event_check(BUTTON_OK) == 1){
        display_force_update = 1;  
        state = STATE_MEASURE;
      }
      break;


    case STATE_MEASURE:
      if(now - time_last_display_update >= TIME_DISPLAY_UPDATE || display_force_update){
        if(display_force_update) display_force_update = 0;
        time_last_display_update = now;
        display.clearDisplay();

        // Test bounding box
        //display.drawRect(0, 0, 128, 64, SH110X_WHITE);

        
        // Title (big brain moment)
        display.setCursor(0, 0);
        static uint8_t misc_dot_count = 1;
        if(misc_dot_count == 1) display_print_middle("Measuring.");
        if(misc_dot_count == 2) display_print_middle("Measuring..");
        if(misc_dot_count == 3) display_print_middle("Measuring...");
        misc_dot_count = misc_dot_count + 1;
        if(misc_dot_count >= 4) misc_dot_count = 1;
        display.drawLine(0, 10, 128, 10, SH110X_WHITE);

        
        // DelV
        display.setCursor(0, 12);
        display_print_middle("Highest dV:");
        display.setCursor(0, 12+8);
        char delV_s[16];
          snprintf(delV_s, sizeof(delV_s), "%.2fV", deltaV);
        display_print_middle(delV_s);
        display.drawLine(0, 28, 128, 28, SH110X_WHITE);

        // BATTERY 1
        display.setCursor(0 +7, 31);
        display.print("Bat 1");

        display.setCursor(0 +7, 41);
        display.print(bat_1.voltage_V, 2);
        display.setCursor(0 + 4*6 +7, 41);
        display.print("V");

        display.setCursor(0 +7, 49);
        display.print(bat_1.SoC_percent, 0);
        display.setCursor(0 + 4*6 +7, 49);
        display.print("%");
        
        // BATTERY 2
        display.setCursor(41 +7, 31);
        display.print("Bat 2");

        display.setCursor(41 +7, 41);
        display.print(bat_2.voltage_V, 2);
        display.setCursor(41 + 4*6 +7, 41);
        display.print("V");

        display.setCursor(41 +7, 49);
        display.print(bat_2.SoC_percent, 0);
        display.setCursor(41 + 4*6 +7, 49);
        display.print("%");
        
        // BATTERY 3
        display.setCursor(83 +7, 31);
        display.print("Bat 3");

        display.setCursor(83 +7, 41);
        display.print(bat_3.voltage_V, 2);
        display.setCursor(83 + 4*6 +7, 41);
        display.print("V");

        display.setCursor(83 +7, 49);
        display.print(bat_3.SoC_percent, 0);
        display.setCursor(83 + 4*6 +7, 49);
        display.print("%");

        // //test
        // display.setCursor(0, 57);
        // display.print(lps_last);


        display.display();
      }

      if(buttons.event_check(BUTTON_OK) == 1|| buttons.event_check(BUTTON_BACK) == 1){
        display_force_update = 1;
        state = STATE_INIT;
      }
      break;


    case STATE_BALANCE:
      if(now - time_last_display_update >= TIME_DISPLAY_UPDATE || display_force_update){
        if(display_force_update) display_force_update = 0;
        time_last_display_update = now;
        display.clearDisplay();

        // Test bounding box
        //display.drawRect(0, 0, 128, 64, SH110X_WHITE);

        // Title (big brain moment)
        display.setCursor(0, 0);
        static uint8_t misc_dot_count = 1;
        if(misc_dot_count == 1) display_print_middle("Balancing.");
        if(misc_dot_count == 2) display_print_middle("Balancing..");
        if(misc_dot_count == 3) display_print_middle("Balancing...");
        misc_dot_count = misc_dot_count + 1;
        if(misc_dot_count >= 4) misc_dot_count = 1;
        display.drawLine(0, 10, 128, 10, SH110X_WHITE);

        // Anim line
        static uint8_t misc_pixel_shift = 0;
        display.setCursor(39-6+misc_pixel_shift, 14);
        display.print(">>>>>>>>>");
        display.fillRect(0, 14, 45, 8, SH110X_BLACK);
        display.fillRect(81, 14, 39, 8, SH110X_BLACK);
        misc_pixel_shift = misc_pixel_shift + 1;
        if(misc_pixel_shift >= 6) misc_pixel_shift = 0;

        // BATTERY OUT BOX
        display.drawRect(34, 12, 9, 11, SH110X_WHITE);
        display.setCursor(34+2, 14);
        display.print(balance_out_num);

        // BATTERY IN BOX 92
        display.drawRect(81+2, 12, 9, 11, SH110X_WHITE);
        display.setCursor(81+2+2, 14);
        display.print(balance_in_num);

        // Info OUT
        display.setCursor(43-6*7, 16+8);
        if(balance_out_num == 1) display.print(bat_1.voltage_V + (sensors.R_OUT*current_mA_out/1000.0f), 2);
        if(balance_out_num == 2) display.print(bat_2.voltage_V + (sensors.R_OUT*current_mA_out/1000.0f), 2);
        if(balance_out_num == 3) display.print(bat_3.voltage_V + (sensors.R_OUT*current_mA_out/1000.0f), 2);
        display.setCursor(43-6, 16+8);
        display.print("V");

        display.setCursor(43-6*7, 16+16);
        display.print(_abs(current_mA_out), 0);
        display.setCursor(43-6*2, 16+16);
        display.print("mA");

        display.setCursor(43-6*7, 16+24);
        display.print(w_out, 2);
        display.setCursor(43-6, 16+24);
        display.print("W");

        // Info IN
        display.setCursor(83+1, 16+8);
        display.print("V");
        display.setCursor(83+6, 16+8);
        char v_in_s[16];
        if(balance_in_num == 1) snprintf(v_in_s, sizeof(v_in_s), "%.2f", bat_1.voltage_V + (sensors.R_IN*current_mA_in/1000.0f));
        if(balance_in_num == 2) snprintf(v_in_s, sizeof(v_in_s), "%.2f", bat_2.voltage_V + (sensors.R_IN*current_mA_in/1000.0f));
        if(balance_in_num == 3) snprintf(v_in_s, sizeof(v_in_s), "%.2f", bat_3.voltage_V + (sensors.R_IN*current_mA_in/1000.0f));
        display_print_right(v_in_s);

        display.setCursor(83+1, 16+16);
        display.print("mA");
        display.setCursor(83+12, 16+16);
        char cur_in_s[16];
        snprintf(cur_in_s, sizeof(cur_in_s), "%.0f", fabsf(current_mA_in));
        display_print_right(cur_in_s);

        display.setCursor(83+1, 16+24);
        display.print("W");
        display.setCursor(83+12, 16+24);
        char w_in_s[16];
        snprintf(w_in_s, sizeof(w_in_s), "%.2f", w_in);
        display_print_right(w_in_s);


        // Middle - Efficiency
        display.setCursor(0, 16+12);
        char eff_s[16];
        snprintf(eff_s, sizeof(eff_s), "%.0f%%", efficiency);
        display_print_middle(eff_s);
        display.setCursor(0, 16+20);
        display_print_middle("Efcy");

        // //test
        // display.setCursor(0, 57);
        // display.print(lps_last);
        // display.setCursor(30, 57);
        // display.print(sensors.R_IN);
        // display.setCursor(80, 57);
        // display.print(sensors.R_OUT);
        


        display.display();
      }
      if(buttons.event_check(BUTTON_OK) == 1 || buttons.event_check(BUTTON_BACK) == 1){
        relay.select(0, 0);
        display_force_update = 1;
        state = STATE_INIT;
      }
      break;

    case STATE_SETTINGS:

      if(now - time_last_display_update >= TIME_DISPLAY_UPDATE || display_force_update){
        if(display_force_update) display_force_update = 0;
        time_last_display_update = now;
        display.clearDisplay();
        switch(settings_page){
          case 0:
             // Write here
            display.setCursor(0, 0);
            display_print_middle("SETTINGS");
            display.drawLine(0,7,200,7,MONOOLED_WHITE);

            display.setCursor(1, settings_offset_y);
            display.print("CURRENT IN: ");
            char settings_in[16];
            snprintf(settings_in, sizeof(settings_in), "%.3f", acs_in);
            display_print_right(settings_in);

            display.setCursor(1, settings_offset_y+10);
            display.print("CURRENT OUT:");
            char settings_out[16];
            snprintf(settings_out, sizeof(settings_out), "%.3f", acs_out);
            display_print_right(settings_out);
            
            display.setCursor(1, settings_offset_y+20);
            display.print("R1 RATIO:");
            char settings_r1[16];
            snprintf(settings_r1, sizeof(settings_r1), "%.3f", ratio1);
            display_print_right(settings_r1);

            display.setCursor(1, settings_offset_y+30);
            display.print("R2 RATIO:");
            char settings_r2[16];
            snprintf(settings_r2, sizeof(settings_r2), "%.3f", ratio2);
            display_print_right(settings_r2);

            display.setCursor(1, settings_offset_y+40);
            display.print("R3 RATIO:");
            char settings_r3[16];
            snprintf(settings_r3, sizeof(settings_r3), "%.3f", ratio3);
            display_print_right(settings_r3);

            display.fillRect(0,settings_cursor_y[settings_cursor], 200, 10, MONOOLED_INVERSE);
            // display.setCursor(0, 12);
            // display_print_right("PRINT RIGHT");

            break;

          case 1:
            display.setCursor(0, 0);
            display_print_middle("SETTINGS");
            display.drawLine(0,7,200,7,MONOOLED_WHITE);

            display.setCursor(1, settings_offset_y);
            display.print("WIRE RES GND:");
            char settings_wire_gnd[16];
            snprintf(settings_wire_gnd, sizeof(settings_wire_gnd), "%.1f", wire0);
            display_print_right(settings_wire_gnd);

            display.setCursor(1, settings_offset_y+10);
            display.print("WIRE RES 1:");
            char settings_wire1[16];
            snprintf(settings_wire1, sizeof(settings_wire1), "%.1f", wire1);
            display_print_right(settings_wire1);
            
            display.setCursor(1, settings_offset_y+20);
            display.print("WIRE RES 2:");
            char settings_wire2[16];
            snprintf(settings_wire2, sizeof(settings_wire2), "%.1f", wire2);
            display_print_right(settings_wire2);

            display.setCursor(1, settings_offset_y+30);
            display.print("WIRE RES 3:");
            char settings_wire3[16];
            snprintf(settings_wire3, sizeof(settings_wire3), "%.1f", wire3);
            display_print_right(settings_wire3);

            display.setCursor(1, settings_offset_y+40);
            display.print("BATT RES 1:");
            char settings_batt1[16];
            snprintf(settings_batt1, sizeof(settings_batt1), "%.1f", bat1);
            display_print_right(settings_batt1);

            display.fillRect(0,settings_cursor_y[settings_cursor], 200, 10, MONOOLED_INVERSE);
            break;

          case 2:
            display.setCursor(0, 0);
            display_print_middle("SETTINGS");
            display.drawLine(0,7,200,7,MONOOLED_WHITE);

            display.setCursor(1, settings_offset_y);
            display.print("BATT RES 2:");
            char settings_batt2[16];
            snprintf(settings_batt2, sizeof(settings_batt2), "%.1f", bat2);
            display_print_right(settings_batt2);

            display.setCursor(1, settings_offset_y+10);
            display.print("BATT RES 3:");
            char settings_bat3[16];
            snprintf(settings_bat3, sizeof(settings_bat3), "%.1f", bat3);
            display_print_right(settings_bat3);

            display.setCursor(1, settings_offset_y+20);
            display.print("CALIBRATE ACS712");

            display.fillRect(0,settings_cursor_y[settings_cursor], 200, 10, MONOOLED_INVERSE);
            break;

          case 3:
            display.setCursor(0,0);
            display_print_middle("CALIBRATING...");
            if(has_calibrated == 0){
              sensors.calibrate_acs_712();
              acs_in = sensors.ACS712_IN_ZERO_VOLTAGE;
              acs_out = sensors.ACS712_OUT_ZERO_VOLTAGE;
              has_calibrated = 1;
            }
            display.clearDisplay();
            display.setCursor(0,0);
            display_print_middle("CALIBRATION DONE");
            display.setCursor(0, 30);
            display_print_middle("RETURN");
            display.fillRect(0,29,200,10, MONOOLED_INVERSE);
            break;
            
        }

        display.display();
      }
      if(buttons.event_check(BUTTON_UP) == 1){
        if (settings_cursor == 0){
          if (settings_page > 0){
            settings_page--;
            settings_cursor = 4;
          }
          else{
            settings_cursor = 0;
          }
        }
        else settings_cursor--;
        display_force_update = 1;
      }
      if(buttons.event_check(BUTTON_DOWN) == 1){
        if (settings_cursor == 4){
          if (settings_page < 2){
            settings_page++;
            settings_cursor = 0;
          }
          else{
            settings_cursor = 4;
          }
        }
        else{
          if (settings_page == 2 && settings_cursor == 2){
            settings_cursor = 2;
          }
          else settings_cursor++;
        }
        display_force_update = 1;
      }
      if(buttons.event_check(BUTTON_ADD) == 1){
        switch(settings_page){
          case 0:
            switch(settings_cursor){
              case 0: acs_in = acs_in + 0.001; break;
              case 1: acs_out = acs_out + 0.001; break;
              case 2: ratio1 = ratio1 + 0.001; break;
              case 3: ratio2 = ratio2 + 0.001; break;
              case 4: ratio3 = ratio3 + 0.001; break;
            }
            break;
          case 1:
            switch(settings_cursor){
              case 0: wire0 = wire0 + 0.1; break;
              case 1: wire1 = wire1 + 0.1; break;
              case 2: wire2 = wire2 + 0.1; break;
              case 3: wire3 = wire3 + 0.1; break;
              case 4: bat1 = bat1 + 0.1; break;
            }
            break;
          case 2:
            switch(settings_cursor){
              case 0: bat2 = bat2 + 0.1; break;
              case 1: bat3 = bat3 + 0.1; break;
            }
          break;
        }
        display_force_update = 1;
      }

      if(buttons.event_check(BUTTON_SUB) == 1){
        switch(settings_page){
          case 0:
            switch(settings_cursor){
              case 0: acs_in = acs_in - 0.001; break;
              case 1: acs_out = acs_out - 0.001; break;
              case 2: ratio1 = ratio1 - 0.001; break;
              case 3: ratio2 = ratio2 - 0.001; break;
              case 4: ratio3 = ratio3 - 0.001; break;
            }
            break;
          case 1:
            switch(settings_cursor){
              case 0: wire0 = wire0 - 0.1; break;
              case 1: wire1 = wire1 - 0.1; break;
              case 2: wire2 = wire2 - 0.1; break;
              case 3: wire3 = wire3 - 0.1; break;
              case 4: bat1 = bat1 - 0.1; break;
            }
            break;
          case 2:
            switch(settings_cursor){
              case 0: bat2 = bat2 - 0.1; break;
              case 1: bat3 = bat3 - 0.1; break;
            }
          break;
        }
        display_force_update = 1;
      }

      if(buttons.event_check(BUTTON_OK) == 1){
        //Serial.println("OK PRESSED");
        if(settings_page == 3){
          settings_page = 2;
          settings_cursor = 2;
        }
        else if(settings_page == 2 && settings_cursor == 2){
          settings_page = 3;
          has_calibrated = 0;
        }
        display_force_update = 1;
      }

      if(buttons.event_check(BUTTON_BACK) == 2){
        display_force_update = 1;
        settings_cursor = 0;
        settings_page = 0;
        state = STATE_INIT;

        pref.putFloat("acs_in", acs_in);
        pref.putFloat("acs_out", acs_out);
        pref.putFloat("RATIO_R1", ratio1);
        pref.putFloat("RATIO_R2", ratio2);
        pref.putFloat("RATIO_R3", ratio3);
        pref.putFloat("WIRE_RES_0", wire0);
        pref.putFloat("WIRE_RES_1", wire1);
        pref.putFloat("WIRE_RES_2", wire2);
        pref.putFloat("WIRE_RES_3", wire3);
        pref.putFloat("BAT_RES_1", bat1);
        pref.putFloat("BAT_RES_2", bat2);
        pref.putFloat("BAT_RES_3", bat3);

        sensors.ACS712_IN_ZERO_VOLTAGE = pref.getFloat("acs_in");
        sensors.ACS712_OUT_ZERO_VOLTAGE = pref.getFloat("acs_out");
        sensors.RATIO_R1 = pref.getFloat("RATIO_R1");
        sensors.RATIO_R2 = pref.getFloat("RATIO_R2");
        sensors.RATIO_R3 = pref.getFloat("RATIO_R3");
        sensors.WIRE_RES_0 = pref.getFloat("WIRE_RES_0");
        sensors.WIRE_RES_1 = pref.getFloat("WIRE_RES_1");
        sensors.WIRE_RES_2= pref.getFloat("WIRE_RES_2");
        sensors.WIRE_RES_3 = pref.getFloat("WIRE_RES_3");
        sensors.BAT_RES_1 = pref.getFloat("BAT_RES_1");              
        sensors.BAT_RES_2 = pref.getFloat("BAT_RES_2");
        sensors.BAT_RES_3 = pref.getFloat("BAT_RES_3");

      }



      break;
    
    case STATE_TEST:
      delay(10);
      if(now - time_last_display_update >= TIME_DISPLAY_UPDATE){
        time_last_display_update = now;


      }
      
      break;

    default:
      state = STATE_TEST;
      break;
  }
}



uint8_t logic_findHighestVoltageBattery() {
  float maxVoltage = bat_1.voltage_V;
  uint8_t maxIndex = 1;

  if (bat_2.voltage_V > maxVoltage) {
    maxVoltage = bat_2.voltage_V;
    maxIndex = 2;
  }
  if (bat_3.voltage_V > maxVoltage) {
    maxVoltage = bat_3.voltage_V;
    maxIndex = 3;
  }

  return maxIndex;
}

uint8_t logic_findLowestVoltageBattery() {
  float minVoltage = bat_1.voltage_V;
  uint8_t minIndex = 1;

  if (bat_2.voltage_V < minVoltage) {
    minVoltage = bat_2.voltage_V;
    minIndex = 2;
  }
  if (bat_3.voltage_V < minVoltage) {
    minVoltage = bat_3.voltage_V;
    minIndex = 3;
  }

  return minIndex;
}