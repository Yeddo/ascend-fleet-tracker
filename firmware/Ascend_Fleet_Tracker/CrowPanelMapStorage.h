#pragma once

#include <SD.h>
#include <SPI.h>
#include <esp_heap_caps.h>
#include "RegionalMapPack.h"

class CrowPanelMapStorage {
  SPIClass bus{FSPI};
  const char* message="Built-in regional map";

public:
  RegionalMapPack pack;

  void load() {
    // The slot's chip-select is fixed on the board. GPIO2 is an unused
    // expansion pin on V1.3–V1.5 and satisfies the library's software CS.
    // Leave the expansion connector clear and keep the BOOT button on GPIO0.
    constexpr int cs=2;
    bus.begin(5,4,6,cs);
    if(SD.begin(cs,bus,16000000,"/sd",1,false)) {
      File file=SD.open("/ascend-region.ascmap",FILE_READ);
      if(file && !file.isDirectory()) {
        message="Built-in map (SD map invalid)";
        const size_t size=file.size();
        if(size>=RegionalMapPack::HEADER_SIZE && size<=RegionalMapPack::MAX_BYTES) {
          auto* data=static_cast<uint8_t*>(heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
          if(data && file.read(data,size)==size && pack.validate(data,size))
            message="Regional map pack loaded from SD";
          else heap_caps_free(data);
        }
      } else message="Built-in map (SD map file missing)";
      file.close();
      SD.end();
    } else message="Built-in map (SD unavailable)";
    bus.end();
    pinMode(cs,INPUT);
    Serial.println(message);
  }

  const char* status() const {return message;}
};
