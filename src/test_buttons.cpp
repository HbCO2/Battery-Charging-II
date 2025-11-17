#include "test_buttons.h"

/*!
 *   @brief  Test function for buttons, run in setup() function
 *
 *   Pins are all set to INPUT_PULLUP mode.
 */
void test_buttons(uint8_t PIN_BUTTON_ADD, uint8_t PIN_BUTTON_SUB,
                  uint8_t PIN_BUTTON_UP, uint8_t PIN_BUTTON_DOWN,
                  uint8_t PIN_BUTTON_OK, uint8_t PIN_BUTTON_BACK){

  pinMode(PIN_BUTTON_ADD , INPUT_PULLUP);
  pinMode(PIN_BUTTON_SUB , INPUT_PULLUP);
  pinMode(PIN_BUTTON_UP  , INPUT_PULLUP);
  pinMode(PIN_BUTTON_DOWN, INPUT_PULLUP);
  pinMode(PIN_BUTTON_OK  , INPUT_PULLUP);
  pinMode(PIN_BUTTON_BACK, INPUT_PULLUP);

  bool test_add = 0;
  bool test_sub = 0;
  bool test_up = 0;
  bool test_down = 0;
  bool test_ok = 0;
  bool test_back = 0;
  uint8_t result = 0b000000;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextColor(SH110X_WHITE);

  display_print_middle("MODULE TEST: BUTTONS");
  display.drawLine(0, 10, 127, 10, SH110X_WHITE);

  display.display();
  delay(1000);

  // Mini loop to test each button
  while(true){
    // purge
    display.fillRect(0, 12, 128, 64-12, SH110X_BLACK);
    display.setCursor(0, 12);

    // read
    test_add =  !digitalRead(PIN_BUTTON_ADD);
    test_back = !digitalRead(PIN_BUTTON_BACK);
    test_sub =  !digitalRead(PIN_BUTTON_SUB);
    test_up =   !digitalRead(PIN_BUTTON_UP);
    test_ok =   !digitalRead(PIN_BUTTON_OK);
    test_down = !digitalRead(PIN_BUTTON_DOWN);

    // Memory
    if (test_add)  result |= (1 << 5);
    if (test_back) result |= (1 << 4);
    if (test_sub)  result |= (1 << 3);
    if (test_up)   result |= (1 << 2);
    if (test_ok)   result |= (1 << 1);
    if (test_down) result |= (1 << 0);

    // status message
    if (result == 0b111111) {
        display.setCursor(0, 30);
        display_print_middle("COMPLETE");
    }
    else{
        display.setCursor(0, 30);
        display_print_middle("ONGOING");
    }


    // Buttons UI
    const uint8_t rect_s = 10;
    display.drawRoundRect(32           , 12, rect_s, rect_s, 3, SH110X_WHITE); //    ADD
    display.drawRoundRect(32-16        , 30, rect_s, rect_s, 3, SH110X_WHITE); // BACK
    display.drawRoundRect(32           , 48, rect_s, rect_s, 3, SH110X_WHITE); //    SUB
    display.drawRoundRect(95    -rect_s, 12, rect_s, rect_s, 3, SH110X_WHITE); //            UP
    display.drawRoundRect(95+16 -rect_s, 30, rect_s, rect_s, 3, SH110X_WHITE); //                OK
    display.drawRoundRect(95    -rect_s, 48, rect_s, rect_s, 3, SH110X_WHITE); //          DOWN

    // highlight
    if(test_add)  display.fillRoundRect(32           , 12, rect_s, rect_s, 3, SH110X_WHITE);
    if(test_back) display.fillRoundRect(32-16        , 30, rect_s, rect_s, 3, SH110X_WHITE);
    if(test_sub)  display.fillRoundRect(32           , 48, rect_s, rect_s, 3, SH110X_WHITE);
    if(test_up)   display.fillRoundRect(95    -rect_s, 12, rect_s, rect_s, 3, SH110X_WHITE);
    if(test_ok)   display.fillRoundRect(95+16 -rect_s, 30, rect_s, rect_s, 3, SH110X_WHITE);
    if(test_down) display.fillRoundRect(95    -rect_s, 48, rect_s, rect_s, 3, SH110X_WHITE);

    // dot for info
    if((result >> 5) & 0x01) display.fillRect(32     -4, 12 +rect_s/2, 2, 2, SH110X_WHITE);
    if((result >> 4) & 0x01) display.fillRect(32-16  -4, 30 +rect_s/2, 2, 2, SH110X_WHITE);
    if((result >> 3) & 0x01) display.fillRect(32     -4, 48 +rect_s/2, 2, 2, SH110X_WHITE);
    if((result >> 2) & 0x01) display.fillRect(95     +2, 12 +rect_s/2, 2, 2, SH110X_WHITE);
    if((result >> 1) & 0x01) display.fillRect(95+16  +2, 30 +rect_s/2, 2, 2, SH110X_WHITE);
    if((result >> 0) & 0x01) display.fillRect(95     +2, 48 +rect_s/2, 2, 2, SH110X_WHITE);
    
    display.display();
    delay(50);
  }
}