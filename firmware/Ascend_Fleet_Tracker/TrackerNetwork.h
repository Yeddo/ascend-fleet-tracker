#pragma once

#include <atomic>
#include "FeedTrust.h"

enum class PollKind : uint8_t { Adsb, Metar, Winds, Clock };

struct FetchStatus {
  bool succeeded=false;
  uint32_t lastSuccess=0,lastFailure=0;
  String error;

  void success(){succeeded=true;lastSuccess=millis();}
  void failure(const String& reason){error=reason;lastFailure=millis();}
};

struct TrackerRequest {
  PollKind kind;
  uint32_t revision=0;
  int index=0;
  time_t valid=0,run=0;
  String url,registration,error;
  int status=0;
  long retryAfter=0;
  size_t length=0;
  uint8_t* body=nullptr;
  ~TrackerRequest(){delete[] body;}
};

class TrackerResponseBuffer : public Stream {
  uint8_t* data;
  const size_t capacity;

public:
  size_t length=0;
  TrackerResponseBuffer(uint8_t* bytes,size_t size):data(bytes),capacity(size){}
  int available() override {return 0;}
  int read() override {return -1;}
  int peek() override {return -1;}
  void flush() override {}
  size_t write(uint8_t byte) override {return write(&byte,1);}
  size_t write(const uint8_t* bytes,size_t size) override {
    if(size>capacity-length)return 0;
    memcpy(data+length,bytes,size);length+=size;return size;
  }
};

bool syncClockFromNomads(time_t observed);

inline void fetchTrackerRequest(TrackerRequest& request) {
  if(request.kind==PollKind::Clock) {
    request.status=syncClockFromNomads(request.valid) ? 200 : 0;
    return;
  }
  WiFiClientSecure client;
  client.setCACert(request.kind==PollKind::Adsb ? ADS_B_ROOT_CA :
    request.kind==PollKind::Metar ? METAR_ROOT_CA : NOMADS_ROOT_CA);
  client.setHandshakeTimeout(6);
  HTTPClient http;
  http.useHTTP10(true);http.setConnectTimeout(5000);http.setTimeout(6000);
  if(!http.begin(client,request.url)){request.error="Request setup failed";return;}
  http.setUserAgent("AscendFleetTracker/0.8");
  const char* headers[]={"Retry-After"};
  http.collectHeaders(headers,1);
  request.status=http.GET();
  request.retryAfter=http.header("Retry-After").toInt();
  if(request.status==200) {
    constexpr int bodyLimit=16000;
    const int declared=http.getSize();
    if(declared>bodyLimit || declared==0)request.error="Unexpected response size";
    else {
      const size_t capacity=declared<0 ? bodyLimit : declared;
      request.body=new(std::nothrow) uint8_t[capacity];
      if(!request.body)request.error="Response allocation failed";
      else {
        TrackerResponseBuffer stream(request.body,capacity);
        const int received=http.writeToStream(&stream);
        if(received>0 && (declared<0 || received==declared) && stream.length==(size_t)received)
          request.length=stream.length;
        else request.error="Incomplete or oversized response";
      }
    }
  } else request.error="HTTP "+String(request.status);
  http.end();
}

class TrackerNetwork {
  QueueHandle_t outgoing=nullptr,incoming=nullptr;
  bool inProgress=false;

  static void worker(void* state) {
    auto& self=*static_cast<TrackerNetwork*>(state);
    for(;;) {
      TrackerRequest* request=nullptr;
      if(xQueueReceive(self.outgoing,&request,portMAX_DELAY)==pdTRUE) {
        fetchTrackerRequest(*request);
        xQueueSend(self.incoming,&request,portMAX_DELAY);
      }
    }
  }

public:
  bool begin() {
    outgoing=xQueueCreate(1,sizeof(TrackerRequest*));
    incoming=xQueueCreate(1,sizeof(TrackerRequest*));
    if(outgoing && incoming && xTaskCreate(worker,"tracker-http",9216,this,1,nullptr)==pdPASS)return true;
    if(outgoing)vQueueDelete(outgoing);
    if(incoming)vQueueDelete(incoming);
    outgoing=incoming=nullptr;
    return false;
  }
  bool busy() const {return inProgress;}
  bool submit(TrackerRequest* request) {
    if(!request)return false;
    if(outgoing && !inProgress && xQueueSend(outgoing,&request,0)==pdTRUE){inProgress=true;return true;}
    delete request;return false;
  }
  TrackerRequest* collect() {
    TrackerRequest* request=nullptr;
    if(inProgress && xQueueReceive(incoming,&request,0)==pdTRUE)inProgress=false;
    return request;
  }
};
