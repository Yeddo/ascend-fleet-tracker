#pragma once

// Included after the tracker drawing and status functions.
bool validReplayFile(File& file,ReplayHeader& header);
const char* replayEndLabel(uint8_t reason);

enum class CrowTab : uint8_t { Live, Metar, Winds, Logbook };
constexpr int CROW_SIDEBAR_X=548,CROW_SIDEBAR_W=244;
constexpr int CROW_TAB_WIDTH=118;
CrowTab crowTab=CrowTab::Live;
bool crowTabPinned=false;
uint8_t crowBrightness=0;
int crowManualZoom=0;
float crowCenterX=0,crowCenterY=0;
lgfx::LGFX_Sprite crowSidebar(&tft);

void serviceCrowBrightness() {
  static uint32_t nextCheck=0;
  static int previous=-1;
  const uint32_t nowMs=millis();
  if((int32_t)(nowMs-nextCheck)<0)return;
  nextCheck=nowMs+1000;
  const time_t now=trackerUtc();
  struct tm local;
  const bool night=now>=1700000000 && localtime_r(&now,&local) &&
    (local.tm_hour>=22 || local.tm_hour<7);
  const int level=(crowBrightness==2 || (crowBrightness==0 && night)) ? 18 : 80;
  if(level!=previous && tft.setBacklightPercent(level))previous=level;
}

void serviceCrowTouch(bool settingsVisible) {
  static bool pressed=false,overMap=false,dragging=false;
  static uint16_t originX=0,originY=0,lastX=0,lastY=0;
  static float originCenterX=0,originCenterY=0;
  uint16_t x,y;
  if(tft.getTouch(&x,&y)) {
    lastX=x;lastY=y;
    if(!pressed) {
      pressed=true;dragging=false;originX=x;originY=y;
      overMap=!settingsVisible && x>=MAP_X && x<MAP_X+MAP_WIDTH &&
        y>=MAP_Y && y<MAP_Y+MAP_HEIGHT;
      originCenterX=panX+(MAP_W-1)/(2.0f*mapZoom);
      originCenterY=panY+(MAP_H-1)/(2.0f*mapZoom);
    }
    const int dx=int(x)-originX,dy=int(y)-originY;
    if(overMap && (dragging || abs(dx)>=6 || abs(dy)>=6)) {
      if(!dragging){crowManualZoom=mapZoom;dragging=true;}
      const float nextX=originCenterX-dx/(MAP_SCALE_X*crowManualZoom);
      const float nextY=originCenterY-dy/(MAP_SCALE_Y*crowManualZoom);
      if(nextX!=crowCenterX || nextY!=crowCenterY) {
        crowCenterX=nextX;crowCenterY=nextY;dirty=true;
      }
    }
    return;
  }
  if(!pressed)return;
  pressed=false;
  if(settingsVisible || dragging || originY<8 || originY>=48 ||
     abs(int(lastX)-originX)>=10 || abs(int(lastY)-originY)>=10)return;
  if(originX>=8 && originX<8+4*CROW_TAB_WIDTH) {
    crowTab=static_cast<CrowTab>((originX-8)/CROW_TAB_WIDTH);
    crowTabPinned=crowTab!=CrowTab::Live;
    dirty=true;
  } else if(originX>=490 && originX<590) {
    int n=0;
    while(n<4 && ZOOM_LEVELS[n]<mapZoom)++n;
    const int step=originX<540 ? -1 : 1;
    crowCenterX=panX+(MAP_W-1)/(2.0f*mapZoom);
    crowCenterY=panY+(MAP_H-1)/(2.0f*mapZoom);
    crowManualZoom=ZOOM_LEVELS[constrain(n+step,0,4)];
    dirty=true;
  } else if(originX>=596 && originX<692) {
    crowManualZoom=0;dirty=true;
  } else if(originX>=700) {
    crowBrightness=(crowBrightness+1)%3;
    if(prefsReady)prefs.putUChar("panelLight",crowBrightness);
    dirty=true;
  }
}

void crowButton(int x,int width,const char* label,bool active=false) {
  const uint16_t bg=active ? brandBlue : tft.color565(25,42,55);
  tft.fillRect(x,8,width,40,bg);
  tft.setTextColor(TFT_WHITE,bg);
  tft.drawString(label,x+9,19,2);
}

void drawCrowToolbar() {
  static const char* const tabs[]={"Aircraft","METAR","Winds Aloft","Logbook"};
  for(int i=0;i<4;++i)crowButton(8+i*CROW_TAB_WIDTH,CROW_TAB_WIDTH-5,tabs[i],int(crowTab)==i);
  crowButton(490,45,"-");crowButton(540,45,"+");
  crowButton(596,96,"Recenter",crowManualZoom!=0);
  const char* const lighting[]={"Light Auto","Light Day","Light Dim"};
  crowButton(700,92,lighting[crowBrightness]);
}

void crowHeading(const String& title) {
  crowSidebar.setTextColor(TFT_CYAN);
  crowSidebar.drawString(title,12,8,4);
}
void crowRow(int y,const char* label,const String& value,uint16_t color=TFT_WHITE) {
  crowSidebar.setTextColor(TFT_LIGHTGREY);
  crowSidebar.drawString(label,12,y,2);
  crowSidebar.setTextColor(color);
  crowSidebar.drawString(value,12,y+18,2);
}
void drawCrowLogbook(const Flight& f) {
  crowHeading(f.reg);
  if(!replayStorageReady){crowRow(54,"LOGBOOK","Replay storage unavailable");return;}
  uint32_t ids[HISTORY_LIMIT];
  const int count=flightHistory(f.reg,ids,HISTORY_LIMIT);
  int y=52;
  for(int n=0;n<count;++n) {
    File file=LittleFS.open(replayPath(f.reg,ids[n]).c_str(),"r");
    ReplayHeader header;
    ReplayPoint last;
    if(!validReplayFile(file,header) || !file.seek(sizeof(header)+(header.count-1)*sizeof(last)) ||
       file.read(reinterpret_cast<uint8_t*>(&last),sizeof(last))!=sizeof(last))continue;
    const String duration=String(last.elapsedMs/60000)+" min recorded";
    const String stamp=header.startedUtc ? aloftUtc(header.startedUtc) : String("UTC start unavailable");
    crowRow(y,stamp.c_str(),duration+" | "+replayEndLabel(header.endReason));y+=48;
  }
  if(y==52)crowRow(y,"SAVED FLIGHTS","No saved flights yet");
  crowRow(327,"REPLAY AND CSV","Open the browser logbook");
}

void drawCrowSidebar(int plane,int airport,bool arrival,bool fresh) {
  const Flight& f=fleet[plane];
  crowSidebar.fillSprite(tft.color565(16,30,41));
  switch(crowTab) {
    case CrowTab::Live:
      if(!fleetCount){crowHeading("Fleet");crowRow(52,"GET STARTED","Add aircraft in browser settings");break;}
      crowHeading(f.reg);
      crowRow(49,arrival ? "DESCENT" : "STATUS",arrival ? String("Near ")+MAP_AIRPORT_NAMES[airport] : fleetReportStatus(plane));
      crowRow(97,"BARO ALTITUDE",fresh ? f.altitude : "--");
      crowRow(143,"GROUND SPEED",fresh && isfinite(f.knots) ? String(lroundf(f.knots))+" kt" : "--");
      crowRow(189,"GROUND TRACK",fresh && isfinite(f.track) ? String(lroundf(f.track)%360)+" deg true" : "--");
      crowRow(235,"VERTICAL SPEED",fresh && isfinite(f.verticalRate) ? String(lroundf(f.verticalRate))+" ft/min" : "--");
      crowRow(281,airport==1 ? "FROM 57D" : "FROM KPHN",fresh ? airportDistance(f,airport) : "--");
      crowRow(327,"POSITION AGE",fleetReportAge(plane),fresh ? TFT_CYAN : TFT_ORANGE);
      break;
    case CrowTab::Metar: {
      crowHeading("KPHN METAR");
      const time_t now=trackerUtc();
      const bool old=weather.have && now>=1700000000 && now-weather.observed>5400;
      const String state=!weather.have ? String("Waiting for report") : old ? String("Old report") :
        (weather.failed || WiFi.status()!=WL_CONNECTED) ? String("Cached report") : weather.category;
      crowRow(52,aloftUtc(weather.observed).c_str(),state,old ? TFT_ORANGE : TFT_WHITE);
      crowRow(98,"WIND",weather.wind+" | "+weather.visibility);
      crowRow(144,"CLOUDS",cloudSummary());
      crowRow(190,"TEMPERATURE / DEW POINT",weather.temperature+" / "+weather.dewpoint);
      crowRow(236,"ALTIMETER",weather.altimeter);
      crowRow(282,"DENSITY ALTITUDE (EST.)",weather.densityAltitude);
      crowRow(328,"ELEVATION / CONDITIONS",weather.elevation+" "+weather.condition);
      break;
    }
    case CrowTab::Winds:
      crowHeading("Winds Aloft");
      crowRow(52,"KPHN | VALID UTC",usableAloft() ? aloftUtc(aloft.valid) : String("No current forecast"));
      for(int i=0;i<4;++i) {
        const String altitude=String(winds::ALTITUDES_FT[i])+" ft MSL";
        const winds::Row& row=aloft.rows[i];
        const String wind=(row.direction<0 ? String("Calm") : String(row.direction)+" true / "+String(row.speed)+" kt");
        crowRow(105+48*i,altitude.c_str(),usableAloft() ? wind+"  "+String(row.temperature)+" C" : "--");
      }
      crowRow(327,"NOAA GFS MODEL RUN",usableAloft() ? aloftUtc(aloft.run) : "--");
      break;
    case CrowTab::Logbook:
      if(fleetCount)drawCrowLogbook(f);
      else {crowHeading("Logbook");crowRow(52,"SAVED FLIGHTS","Add aircraft to begin");}
      break;
  }
  crowSidebar.pushSprite(CROW_SIDEBAR_X,MAP_Y);
}

void renderCrowPanel(bool wasAccess) {
  static int lastPlane=-1,lastPage=-99,lastAirport=-1;
  static int lastToolbar=-1;
  static bool lastFresh=false;
  const int page=displayPage();
  if(page!=lastPage && (!autoCycle || !crowTabPinned)) {
    crowTab=page==PAGE_WEATHER ? CrowTab::Metar : page==PAGE_ALOFT ? CrowTab::Winds : CrowTab::Live;
  }
  lastPage=page;
  const bool arrival=arrivalFlight>=0 && autoCycle && arrivalFocus;
  const int plane=arrival ? arrivalFlight : selected,airport=arrival ? arrivalAirport : mapAirport;
  const bool fresh=isFresh(plane);
  const bool redrawMap=dirty || wasAccess || plane!=lastPlane || airport!=lastAirport || fresh!=lastFresh;
  const int toolbar=int(crowTab)+4*crowBrightness+12*(crowManualZoom!=0);
  if(wasAccess)tft.fillScreen(TFT_BLACK);
  if(wasAccess || toolbar!=lastToolbar){drawCrowToolbar();lastToolbar=toolbar;}
  if(redrawMap) {
    if(crowManualZoom) {
      mapZoom=crowManualZoom;mapAutoFramed=false;
      frameMap(crowCenterX,crowCenterY);
    } else if(arrival)frameArrivalMap(plane,airport);
    else updateMapView();
    paintMap(plane,fresh);
    lastPlane=plane;lastAirport=airport;lastFresh=fresh;
  }
  drawCrowSidebar(plane,airport,arrival,fresh);
  const bool metarCached=weather.have && (weather.failed || WiFi.status()!=WL_CONNECTED ||
    (trackerUtc()>=1700000000 && trackerUtc()-weather.observed>5400));
  const String footer="KPHN  "+weather.category+(metarCached ? " (cached)" : "")+"  |  "+weather.wind+"  |  "+weather.visibility+
    "     "+aloftUtc(weather.observed);
  const bool connected=WiFi.status()==WL_CONNECTED;
  const char* status=wifiTesting ? "Joining Wi-Fi" : !connected ? "Wi-Fi offline" :
    !fleetCount ? "Add aircraft" : feedState==FEED_RATE_LIMITED ? "Feed rate limited" :
    feedState==FEED_ERROR ? "Feed unavailable" : fresh ? (arrival ? "Arrival view" : "Live position") :
    fleet[plane].have ? "Stale position" : feedState==FEED_WAITING ? "Checking feed" : "No aircraft report";
  tft.fillRect(8,450,784,22,tft.color565(16,30,41));
  tft.setTextColor(TFT_LIGHTGREY,tft.color565(16,30,41));tft.drawString(footer,16,452,2);
  tft.drawFastVLine(608,453,15,TFT_DARKGREY);
  tft.setTextColor(fresh && connected ? TFT_CYAN : TFT_ORANGE,tft.color565(16,30,41));
  tft.drawString(status,624,452,2);
  dirty=false;
}
