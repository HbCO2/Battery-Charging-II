#include "display.h"
#include <Wire.h>
#include <string.h>

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup_display() {
    i2c_bus_recover();

    Wire.begin(PIN_SDA, PIN_SCL);
    if (!display.begin(SCREEN_ADDRESS, true)) {
        // Display initialization failed
        return;
    }
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(0, 0);
    display.display();
}

void loop_display() {
}

void i2c_bus_recover() {
  pinMode(PIN_SCL, INPUT_PULLUP);
  pinMode(PIN_SDA, INPUT_PULLUP);
  delayMicroseconds(5);

  for (int i = 0; i < 9 && digitalRead(PIN_SDA) == LOW; ++i) {
    pinMode(PIN_SCL, OUTPUT_OPEN_DRAIN); digitalWrite(PIN_SCL, LOW);
    delayMicroseconds(5);
    pinMode(PIN_SCL, INPUT_PULLUP);
    delayMicroseconds(5);
  }

  if (digitalRead(PIN_SCL) == HIGH) {
    pinMode(PIN_SDA, OUTPUT_OPEN_DRAIN); digitalWrite(PIN_SDA, LOW);
    delayMicroseconds(5);
    pinMode(PIN_SDA, INPUT_PULLUP);
    delayMicroseconds(5);
  }
}

void display_print_middle(const char *text, bool print_from_current_cursor){
  // Assuming text size is 1, sooooo:
  // Width = 6, height = 8
  uint8_t current_x = print_from_current_cursor ? uint8_t(display.getCursorX()) : 0;
  uint8_t current_y = uint8_t(display.getCursorY());
  uint8_t character_count = uint8_t(strlen(text));

  display.setCursor(((SCREEN_WIDTH-current_x)/2) - character_count*3 , current_y); 
  display.println(text);
}

void display_print_right(const char *text, const char *infill){
  // Assuming text size is 1, sooooo:
  // Width = 6px, height = 8px

  uint8_t current_y = uint8_t(display.getCursorY());
  uint8_t character_count = uint8_t(strlen(text));
  uint8_t infillCount = 0;

  if(infill != nullptr){
    uint8_t current_x = uint8_t(display.getCursorX());
    //uint8_t infillCount = uint8_t(floor(((float(SCREEN_WIDTH) - float(current_x)) / 6) - character_count));
    infillCount = ((SCREEN_WIDTH - current_x) / 6) - character_count;
    character_count = character_count + infillCount; // text + infill 
  }

  display.setCursor(SCREEN_WIDTH - (6 * character_count), current_y);

  if(infill != nullptr && infillCount > 0) {
     for(uint8_t i = 0; i < infillCount; ++i) {
         display.print(infill);
     }
  }
  display.println(text);
}

void anim_battery_11_18(bool redraw){
  static uint8_t frame1 =0;
  static uint8_t frame2 =4;
  static uint8_t frame3 =8;

  if(redraw){
    display.fillRect(  15, 12, 11, 18, SH110X_BLACK);
    display.drawBitmap(15, 12, epd_bitmap_anim_battery_11_18[frame1], 11, 18, SH110X_WHITE);

    display.fillRect(  57, 12, 11, 18, SH110X_BLACK);
    display.drawBitmap(57, 12, epd_bitmap_anim_battery_11_18[frame2], 11, 18, SH110X_WHITE);

    display.fillRect(  99, 12, 11, 18, SH110X_BLACK);
    display.drawBitmap(99, 12, epd_bitmap_anim_battery_11_18[frame3], 11, 18, SH110X_WHITE);
    return;
  }

  
  if(now - time_anim_battery_11_18_1 >= TIME_DELAY_FRAME[frame1]){
    time_anim_battery_11_18_1 = now;

    display.fillRect(  15, 12, 11, 18, SH110X_BLACK);
    display.drawBitmap(15, 12, epd_bitmap_anim_battery_11_18[frame1], 11, 18, SH110X_WHITE);

    display.display();

    frame1 = frame1 + 1;
    if(frame1 > epd_bitmap_anim_battery_11_1_LEN-1) frame1 = 0;
  }

  
  if(now - time_anim_battery_11_18_2 >= TIME_DELAY_FRAME[frame2]){
    time_anim_battery_11_18_2 = now;

    display.fillRect(  57, 12, 11, 18, SH110X_BLACK);
    display.drawBitmap(57, 12, epd_bitmap_anim_battery_11_18[frame2], 11, 18, SH110X_WHITE);

    display.display();

    frame2 = frame2 + 1;
    if(frame2 > epd_bitmap_anim_battery_11_1_LEN-1) frame2 = 0;
  }
  
  
  if(now - time_anim_battery_11_18_3 >= TIME_DELAY_FRAME[frame3]){
    time_anim_battery_11_18_3 = now;

    display.fillRect(  99, 12, 11, 18, SH110X_BLACK);
    display.drawBitmap(99, 12, epd_bitmap_anim_battery_11_18[frame3], 11, 18, SH110X_WHITE);
    display.display();

    frame3 = frame3 + 1;
    if(frame3 > epd_bitmap_anim_battery_11_1_LEN-1) frame3 = 0;
  }
}