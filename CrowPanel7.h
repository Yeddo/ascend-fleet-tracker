#pragma once

#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>

// Elecrow CrowPanel Advance 7-inch ESP32-S3, board revisions 1.3 through 1.5.
class CrowPanel7 : public lgfx::LGFX_Device {
  lgfx::Bus_RGB bus;
  lgfx::Panel_RGB panel;
  lgfx::Touch_GT911 touch;

  static bool command(uint8_t value) {
    return lgfx::i2c::transactionWrite(0,0x30,&value,1,400000).has_value();
  }

public:
  CrowPanel7() {
    auto display=panel.config();
    display.panel_width=display.memory_width=800;
    display.panel_height=display.memory_height=480;
    panel.config(display);
    auto storage=panel.config_detail();
    storage.use_psram=1;
    panel.config_detail(storage);

    auto rgb=bus.config();
    rgb.panel=&panel;
    rgb.pin_d0=21;rgb.pin_d1=47;rgb.pin_d2=48;rgb.pin_d3=45;rgb.pin_d4=38;
    rgb.pin_d5=9;rgb.pin_d6=10;rgb.pin_d7=11;rgb.pin_d8=12;rgb.pin_d9=13;rgb.pin_d10=14;
    rgb.pin_d11=7;rgb.pin_d12=17;rgb.pin_d13=18;rgb.pin_d14=3;rgb.pin_d15=46;
    rgb.pin_henable=42;rgb.pin_vsync=41;rgb.pin_hsync=40;rgb.pin_pclk=39;
    rgb.freq_write=16000000;
    rgb.hsync_front_porch=8;rgb.hsync_pulse_width=4;rgb.hsync_back_porch=8;
    rgb.vsync_front_porch=8;rgb.vsync_pulse_width=4;rgb.vsync_back_porch=8;
    rgb.hsync_polarity=0;rgb.vsync_polarity=0;rgb.pclk_idle_high=1;
    bus.config(rgb);
    panel.setBus(&bus);

    auto input=touch.config();
    input.x_min=0;input.x_max=800;input.y_min=0;input.y_max=480;
    input.i2c_port=0;input.i2c_addr=0x5d;input.pin_sda=15;input.pin_scl=16;
    input.pin_int=-1;input.pin_rst=-1;input.freq=400000;
    input.offset_rotation=0;input.bus_shared=false;
    touch.config(input);
    panel.setTouch(&touch);
    setPanel(&panel);
  }

  bool start() {
    if(!lgfx::i2c::init(0,15,16).has_value())return false;
    delay(50);
    const uint8_t idRegister[]={0x81,0x40};
    uint8_t id=0;
    bool touchReady=false;
    for(int attempt=0;attempt<3 && !touchReady;++attempt) {
      touchReady=lgfx::i2c::transactionWriteRead(0,0x5d,idRegister,2,&id,1,400000).has_value();
      if(touchReady)break;
      command(250); // Ask the board controller to activate the touchscreen.
      // Elecrow's startup example holds the touch address-select line low during reset.
      pinMode(1,OUTPUT);
      digitalWrite(1,LOW);
      delay(120);
      pinMode(1,INPUT);
    }
    if(!touchReady)Serial.println("CrowPanel touch startup probe failed");
    if(!init())return false;
    setRotation(0);
    if(!setBacklightPercent(80))Serial.println("CrowPanel backlight controller unavailable");
    return true;
  }

  bool setBacklightPercent(int percent) {
    // The CrowPanel controller uses 0 for full brightness and 245 for off.
    return command((uint8_t)((100-constrain(percent,1,100))*244/100));
  }
};

using lgfx::colors::TFT_BLACK;
using lgfx::colors::TFT_CYAN;
using lgfx::colors::TFT_DARKGREY;
using lgfx::colors::TFT_LIGHTGREY;
using lgfx::colors::TFT_ORANGE;
using lgfx::colors::TFT_RED;
using lgfx::colors::TFT_WHITE;
