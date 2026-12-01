#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// AFM1 stores little-endian points normalized to the tracker map bounds.
struct RegionalRoad {
  uint16_t x1,y1,x2,y2;
  uint8_t kind,reserved;
};
struct RegionalPlace {
  uint16_t x,y;
  uint8_t kind;
  char name[29];
};
struct RegionalMapPack {
  static constexpr size_t HEADER_SIZE=12;
  static constexpr unsigned MAX_ROADS=32000,MAX_PLACES=1024;
  static constexpr size_t MAX_BYTES=HEADER_SIZE+MAX_ROADS*sizeof(RegionalRoad)+MAX_PLACES*sizeof(RegionalPlace);

  const uint8_t* data=nullptr;
  unsigned roadCount=0,placeCount=0;

  RegionalRoad road(unsigned index) const {
    RegionalRoad record;
    memcpy(&record,data+HEADER_SIZE+index*sizeof(record),sizeof(record));
    return record;
  }
  RegionalPlace place(unsigned index) const {
    RegionalPlace record;
    memcpy(&record,data+HEADER_SIZE+roadCount*sizeof(RegionalRoad)+index*sizeof(record),sizeof(record));
    return record;
  }
  bool validate(const uint8_t* bytes,size_t size) {
    if(!bytes || size<HEADER_SIZE || size>MAX_BYTES || memcmp(bytes,"AFM1",4)!=0)return false;
    uint32_t expectedCrc=0;
    uint16_t roads=0,places=0;
    memcpy(&expectedCrc,bytes+4,sizeof(expectedCrc));
    memcpy(&roads,bytes+8,sizeof(roads));
    memcpy(&places,bytes+10,sizeof(places));
    if(!roads || roads>MAX_ROADS || places>MAX_PLACES ||
       size!=HEADER_SIZE+roads*sizeof(RegionalRoad)+places*sizeof(RegionalPlace))return false;

    uint32_t crc=0xffffffffU;
    for(size_t i=HEADER_SIZE;i<size;++i) {
      crc^=bytes[i];
      for(int bit=0;bit<8;++bit)crc=(crc>>1)^((crc&1) ? 0xedb88320U : 0);
    }
    if((crc^0xffffffffU)!=expectedCrc)return false;

    RegionalMapPack candidate;
    candidate.data=bytes;candidate.roadCount=roads;candidate.placeCount=places;
    for(unsigned i=0;i<roads;++i) {
      const RegionalRoad line=candidate.road(i);
      if(line.kind>4 || line.reserved)return false;
    }
    for(unsigned i=0;i<places;++i) {
      const RegionalPlace label=candidate.place(i);
      if(label.kind>2 || !label.name[0] || label.name[28])return false;
      for(const char* c=label.name;*c;++c)if(*c<32 || *c>=127)return false;
    }
    *this=candidate;
    return true;
  }
};
static_assert(sizeof(RegionalRoad)==10 && sizeof(RegionalPlace)==34,"Unexpected regional map layout");
