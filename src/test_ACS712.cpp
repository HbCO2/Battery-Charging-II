#include "test_ACS712.h"

/*!
 *   @brief  Test function for ACS712, run in setup() function
 *
 *   Make sure display (SH110X) is ready.
 *   @param PIN_ACS712_IN For input side of ACS712
 *   @param PIN_AC712_OUT for output side of ACS712
 */
void test_ACS712(uint8_t PIN_ACS712_IN, uint8_t PIN_ACS712_OUT){
  bool test_1 = 0;
  bool test_2 = 0;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextColor(SH110X_WHITE);

  display_print_middle("MODULE TEST: ACS712");
  display.drawLine(0, 10, 127, 10, SH110X_WHITE);

  display.display();
  delay(1000);


  // Test 1
  for(int i = 0; i < 5; i++){
    display.fillRect(0, 12, 128, 64-12, SH110X_BLACK);
    display.setCursor(0, 12);
    display.print("Measuring pin ");
    display.println(PIN_ACS712_IN);

    uint16_t voltage = analogReadMilliVolts(PIN_ACS712_IN);
    static uint16_t voltageData[5];
    voltageData[i] = voltage;

    if(i == 4){
      test_1 = true;  // Start assuming success
      for(int j = 0; j < 5; j++){
        if(voltageData[j] < 1000) {
          test_1 = false;  // Fail if one is < 1V
          break;
        }
      }
    }

    char text[16];
    sprintf(text, "%u mV", voltage);
    display_print_right(text, ".");

    display.display();
    delay(500);
  }
  
  display.fillRect(0, 12, 128, 64-12, SH110X_BLACK);
  display.setCursor(0, 12);
  display.print("Measuring pin ");
  display.println(PIN_ACS712_IN);

  if(test_1) display_print_right("SUCCESS", ".");
  else display_print_right("FAIL", ".");
  display.display();
  delay(1000);
  


  
  // Test 2
  for(int i = 0; i < 5; i++){
    display.fillRect(0, 32, 128, 64-32, SH110X_BLACK);
    display.setCursor(0, 32);
    display.print("Measuring pin ");
    display.println(PIN_ACS712_OUT);

    uint16_t voltage = analogReadMilliVolts(PIN_ACS712_OUT);
    static uint16_t voltageData2[5];
    voltageData2[i] = voltage;

    if(i == 4){
      test_2 = true;  // Default is success, unless...
      for(int j = 0; j < 5; j++){
        if(voltageData2[j] < 1000) {
          test_2 = false;  // Fail if one is < 1V
          break;
        }
      }
    }

    char text[16];
    sprintf(text, "%u mV", voltage);
    display_print_right(text, ".");

    display.display();
    delay(500);
  }

  display.fillRect(0, 32, 128, 64-32, SH110X_BLACK);
  display.setCursor(0, 32);
  display.print("Measuring pin ");
  display.println(PIN_ACS712_OUT);

  if(test_2) display_print_right("SUCCESS", ".");
  else display_print_right("FAIL", ".");
  display.display();

  delay(1000);

  display.setCursor(0, 52);
  if(test_1 && test_2) display_print_middle("TEST SUCCESS!");
  else display_print_middle("TEST FAILED!");

  display.display();

  // Done
  while (1) delay(10);
}