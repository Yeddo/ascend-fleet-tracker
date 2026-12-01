#pragma once
#include <Arduino.h>

constexpr uint16_t REPLAY_CAPACITY=128;
constexpr int16_t REPLAY_NO_ALTITUDE=INT16_MIN;
constexpr uint16_t REPLAY_NO_SPEED=UINT16_MAX;
constexpr uint32_t REPLAY_MAGIC=0x31525041; // Format version 1.
constexpr uint32_t CHECKPOINT_MAGIC=0x31435041;
constexpr uint32_t CHECKPOINT_INTERVAL_MS=120000;
constexpr uint32_t FLIGHT_SIGNAL_TIMEOUT_MS=600000;
constexpr int HISTORY_LIMIT=5;
enum FlightEventType : uint8_t {
  EVENT_NONE, EVENT_AIRBORNE, EVENT_GROUND, EVENT_LOST, EVENT_RETURNED, EVENT_INTERRUPTED, EVENT_RESUMED
};

struct FlightEvent {
  uint32_t sequence=0,atMillis=0;
  FlightEventType type=EVENT_NONE;
};

struct ReplayPoint {
  int32_t latE6,lonE6;
  uint32_t elapsedMs;
  int16_t altitudeFt;
  uint16_t speedKt;
  uint8_t gap;
  uint8_t reserved[3];
};

struct ReplayHeader {
  uint32_t magic=REPLAY_MAGIC,startedUtc=0;
  uint16_t count=0;
  uint8_t endReason=EVENT_NONE,reserved=0;
};
struct CheckpointMeta {
  uint32_t flightId,stepMs,lastFixUtc;
};

struct FlightReplay {
  ReplayHeader header;
  ReplayPoint points[REPLAY_CAPACITY],latest;
  FlightEvent events[4];
  uint32_t firstFix=0,lastAirborne=0,stepMs=5000;
  uint32_t flightId=0,lastCheckpoint=0;
  uint8_t eventIndex=0,groundReports=0;
  bool active=false,signalLost=false,pendingGap=false,savePending=false,saveFailed=false;
  bool checkedCheckpoint=false,recovering=false,hasCheckpoint=false;

  void start(uint32_t fixMillis,uint32_t utc) {
    header=ReplayHeader{};
    header.startedUtc=utc;
    firstFix=fixMillis;lastAirborne=millis();stepMs=5000;
    groundReports=0;active=true;signalLost=false;pendingGap=true;recovering=false;
    flightId=0;lastCheckpoint=0;hasCheckpoint=false;
    savePending=false;saveFailed=false;
  }

  void append(const ReplayPoint& p) {
    if(header.count==REPLAY_CAPACITY) {
      // Keep the first fix and every other later fix, carrying gaps forward.
      for(uint16_t i=1;i<REPLAY_CAPACITY/2;++i) {
        const bool gap=points[i*2-1].gap || points[i*2].gap;
        points[i]=points[i*2];points[i].gap=gap;
      }
      points[REPLAY_CAPACITY/2]=points[REPLAY_CAPACITY-1];
      header.count=REPLAY_CAPACITY/2+1;
      if(stepMs<120000)stepMs*=2;
    }
    points[header.count++]=p;
  }

  void record(ReplayPoint p,bool split) {
    pendingGap|=split;
    if(header.count && (int32_t)(p.elapsedMs-latest.elapsedMs)<=0)return;
    p.gap=pendingGap;
    latest=p;
    if(!header.count || p.gap || p.elapsedMs-points[header.count-1].elapsedMs>=stepMs) {
      append(p);pendingGap=false;
    }
  }

  void finish(FlightEventType reason) {
    if(header.count && latest.elapsedMs>points[header.count-1].elapsedMs)append(latest);
    header.endReason=reason;
    active=false;savePending=header.count>0;
  }
};

static_assert(sizeof(ReplayHeader)==12 && sizeof(ReplayPoint)==20,"Replay file layout changed");
