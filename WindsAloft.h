#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

// NOAA GRIB2 templates 3.0 / 4.0 / 5.0. The NOMADS subset uses regular
// lat/lon and simple packing. Reject unsupported layouts rather than guess.
// https://www.nco.ncep.noaa.gov/pmb/docs/grib2/grib2_doc/
namespace winds {
constexpr unsigned LEVELS[]={950,900,850,800,750,700,650,600};
constexpr int ALTITUDES_FT[]={3000,6000,9000,12000};
struct Cycle { unsigned year,month,day,hour,lead; };
struct Row { int direction,speed,temperature; };
enum Field { HEIGHT,TEMP,EAST_WIND,NORTH_WIND };

inline uint32_t be(const uint8_t* p,unsigned bytes) {
  uint32_t value=0;
  for(unsigned i=0;i<bytes;++i)value=(value<<8)|p[i];
  return value;
}
inline int32_t signedMagnitude(const uint8_t* p,unsigned bytes) {
  uint32_t value=be(p,bytes),sign=1UL<<(bytes*8-1);
  return value&sign ? -static_cast<int32_t>(value&~sign) : static_cast<int32_t>(value);
}
inline float unpack(const uint8_t* data,unsigned bits,unsigned i,float ref,int binary,int decimal) {
  uint32_t value=0;
  for(unsigned bit=i*bits;bit<(i+1)*bits;++bit)value=(value<<1)|((data[bit/8]>>(7-bit%8))&1);
  return (ref+std::ldexp(static_cast<float>(value),binary))*std::pow(10.0f,-decimal);
}
inline float sample(const uint8_t* grid,const uint8_t* rep,const uint8_t* packed,size_t bytes,
                    float latitude,float longitude) {
  unsigned nx=be(grid+30,4),ny=be(grid+34,4),bits=rep[19];
  // Longitudes increase; latitude may increase or decrease. No alternating rows.
  if(nx<2 || ny<2 || nx>64 || ny>64 || bits>24 || (grid[71]&~0x40) ||
     (grid[54]&0x08) || be(grid+38,4)!=0 ||
     be(grid+6,4)!=nx*ny || be(rep+5,4)!=nx*ny ||
     (nx*ny*bits+7)/8>bytes)return NAN;
  const float xStride=be(grid+63,4)*0.000001f,yStride=be(grid+67,4)*0.000001f;
  if(xStride<=0 || yStride<=0)return NAN;
  const float lon0=be(grid+50,4)*0.000001f,lat0=signedMagnitude(grid+46,4)*0.000001f;
  float x=(longitude-lon0)/xStride,y=(latitude-lat0)/((grid[71]&0x40) ? yStride : -yStride);
  if(x<0 || y<0 || x>nx-1 || y>ny-1)return NAN;
  unsigned ix=static_cast<unsigned>(x),iy=static_cast<unsigned>(y);
  if(ix==nx-1)--ix;
  if(iy==ny-1)--iy;
  x-=ix;y-=iy;
  const uint32_t refBits=be(rep+11,4);
  float ref;
  std::memcpy(&ref,&refBits,sizeof(ref));
  const int binary=signedMagnitude(rep+15,2),decimal=signedMagnitude(rep+17,2);
  if(!std::isfinite(ref) || std::abs(binary)>40 || std::abs(decimal)>9)return NAN;
  unsigned i=iy*nx+ix;
  const float a=unpack(packed,bits,i,ref,binary,decimal),b=unpack(packed,bits,i+1,ref,binary,decimal);
  const float c=unpack(packed,bits,i+nx,ref,binary,decimal),d=unpack(packed,bits,i+nx+1,ref,binary,decimal);
  return (a+(b-a)*x)*(1-y)+(c+(d-c)*x)*y;
}

inline bool decode(const uint8_t* body,size_t size,const Cycle& cycle,float latitude,float longitude,Row (&rows)[4]) {
  float values[8][4]={};
  uint8_t masks[8]={};
  if(longitude<0)longitude+=360;
  for(size_t offset=0;offset<size;) {
    const uint8_t* msg=body+offset;
    if(size-offset<20 || std::memcmp(msg,"GRIB",4)!=0 || msg[6]!=0 || msg[7]!=2 || be(msg+8,4))return false;
    const size_t length=be(msg+12,4);
    if(length<20 || length>size-offset || std::memcmp(msg+length-4,"7777",4)!=0)return false;
    const uint8_t* id=nullptr,*grid=nullptr,*product=nullptr,*rep=nullptr,*bitmap=nullptr,*data=nullptr;
    size_t dataBytes=0;
    for(size_t at=16;at<length-4;) {
      const uint8_t* s=msg+at;
      if(length-4-at<5)return false;
      const size_t n=be(s,4);
      if(n<5 || n>length-4-at)return false;
      switch(s[4]) {
        case 1: if(n<21 || id)return false; id=s; break;
        case 2: break;
        case 3: if(n!=72 || grid || be(s+12,2))return false; grid=s; break;
        case 4: if(n!=34 || product || be(s+7,2))return false; product=s; break;
        case 5: if(n!=21 || rep || be(s+9,2))return false; rep=s; break;
        case 6: if(n!=6 || bitmap || s[5]!=255)return false; bitmap=s; break;
        case 7: if(data)return false; data=s+5; dataBytes=n-5; break;
        default:return false;
      }
      at+=n;
    }
    if(!id || !grid || !product || !rep || !bitmap || !data ||
       be(id+5,2)!=7 || be(id+12,2)!=cycle.year || id[14]!=cycle.month || id[15]!=cycle.day ||
       id[16]!=cycle.hour || id[17]!=0 || product[17]!=1 || be(product+18,4)!=cycle.lead ||
       product[22]!=100 || product[23]!=0)return false;
    int field=-1;
    if(product[9]==3 && product[10]==5)field=HEIGHT;
    if(product[9]==0 && product[10]==0)field=TEMP;
    if(product[9]==2 && product[10]==2)field=EAST_WIND;
    if(product[9]==2 && product[10]==3)field=NORTH_WIND;
    const unsigned pressure=be(product+24,4);
    size_t level=0;
    while(level<8 && LEVELS[level]*100!=pressure)++level;
    if(level==8 || field<0 || (masks[level]&(1U<<field)))return false;
    float value=sample(grid,rep,data,dataBytes,latitude,longitude);
    if(!std::isfinite(value) ||
       (field==HEIGHT && (value<-500 || value>7000)) ||
       (field==TEMP && (value<175 || value>340)) ||
       (field>=EAST_WIND && std::abs(value)>150))return false;
    values[level][field]=value;
    masks[level]|=1U<<field;
    offset+=length;
  }
  for(unsigned i=0;i<8;++i)if(masks[i]!=15 || (i && values[i][HEIGHT]<=values[i-1][HEIGHT]))return false;
  for(unsigned row=0;row<4;++row) {
    const float height=ALTITUDES_FT[row]*0.3048f;
    unsigned i=1;
    while(i<8 && values[i][HEIGHT]<height)++i;
    if(i==8 || height<values[i-1][HEIGHT])return false;
    const float fraction=(height-values[i-1][HEIGHT])/(values[i][HEIGHT]-values[i-1][HEIGHT]);
    auto at=[&](Field k){return values[i-1][k]+fraction*(values[i][k]-values[i-1][k]);};
    const float u=at(EAST_WIND),v=at(NORTH_WIND);
    const int speed=std::lround(std::sqrt(u*u+v*v)*1.943844f);
    // The vector points where wind goes. Reverse it for wind-from direction.
    const int direction=speed ? (std::lround(std::atan2(-u,-v)*57.2957795f)+360)%360 : -1;
    rows[row]={direction,speed,static_cast<int>(std::lround(at(TEMP)-273.15f))};
  }
  return true;
}
}
