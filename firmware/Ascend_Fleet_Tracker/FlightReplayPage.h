#pragma once
#include <Arduino.h>

static const char FLIGHT_REPLAY_PAGE[] PROGMEM=R"HTML(
<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Flight replay | Ascend Aviation</title>
<style>
body{margin:24px auto;padding:0 16px;max-width:760px;font:16px system-ui;color:#eef4fa;background:#101b24}
a{color:#8bc7ff}svg{display:block;width:100%;background:#142937;border:1px solid #456;border-radius:10px}
input[type=range]{width:100%;margin:12px 0}button{font:inherit;padding:8px 16px}
#time,#stats{font-variant-numeric:tabular-nums}small{color:#bbcbd7}
#places text{fill:#f1f5f9;stroke:#101b24;stroke-width:3;paint-order:stroke;font-size:13px}
</style>
<a href="/">Back to tracker</a><h1 id="title">Flight replay</h1>
<p id="summary" role="status">Loading saved flight...</p>
<section id="player" hidden>
<svg viewBox="0 0 640 360" role="img" aria-label="North-up replay map of recorded flight fixes">
<defs><pattern id="grid" width="40" height="40" patternUnits="userSpaceOnUse">
<path d="M40 0H0V40" fill="none" stroke="#274455"/></pattern></defs>
<rect width="640" height="360" fill="url(#grid)"/>
<image id="basemap" preserveAspectRatio="none"/>
<g id="places"></g>
<text x="610" y="22" fill="#bbcbd7">N</text>
<path id="track" fill="none" stroke="#587483" stroke-width="2"/>
<path id="played" fill="none" stroke="#72e6ff" stroke-width="3"/>
<circle id="position" r="6" fill="#ffd56b" stroke="#101b24" stroke-width="2"/>
</svg>
<label for="seek">Recorded position <output id="index"></output></label>
<input id="seek" type="range" min="0" value="0">
<button id="play" type="button">Play</button>
<a id="csv">Download CSV</a>
<p id="time"></p><p id="stats"></p>
<small id="map-note"></small>
<p><small>Playback steps through recorded fixes. Track gaps indicate missing coverage or a break in recorded positions.</small></p>
</section>
<script>
const el = id => document.getElementById(id);
const query=new URLSearchParams(location.search);
const recording=new URLSearchParams({plane:query.get('plane') ?? ''});
if(query.has('id'))recording.set('id',query.get('id'));
const clock = seconds => {
  const h=Math.floor(seconds/3600), m=Math.floor(seconds/60)%60, s=seconds%60;
  return h+':'+String(m).padStart(2,'0')+':'+String(s).padStart(2,'0');
};
function drawReplayMap(flight, worldX, screenX, screenY) {
  const [west,south,east,north,width,height]=flight.map;
  const westX=worldX(west), eastX=westX+(east-west)*worldX.scale;
  const halfX=(eastX-westX)/(2*(width-1)), halfY=(north-south)/(2*(height-1));
  const left=screenX(westX-halfX), right=screenX(eastX+halfX);
  const top=screenY(north+halfY), bottom=screenY(south-halfY);
  const note=el('map-note');
  if(right<0 || left>640 || bottom<0 || top>360) {
    note.textContent='Track outside the stored regional map. The grid is north-up.';
    return;
  }
  const map=el('basemap');
  map.setAttribute('x',left);map.setAttribute('y',top);
  map.setAttribute('width',right-left);map.setAttribute('height',bottom-top);
  map.addEventListener('error',()=>{
    el('places').replaceChildren();
    note.textContent='Regional map unavailable. The track remains visible.';
  });
  map.setAttribute('href','/replay-map.svg');
  const ns='http://www.w3.org/2000/svg';
  for(const [name,lat,lon] of flight.places) {
    const x=screenX(westX+(lon-west)*worldX.scale), y=screenY(lat);
    if(x<4 || x>635 || y<12 || y>354)continue;
    const dot=document.createElementNS(ns,'circle'), label=document.createElementNS(ns,'text');
    dot.setAttribute('cx',x);dot.setAttribute('cy',y);dot.setAttribute('r',3);dot.setAttribute('fill','#dce9ed');
    label.setAttribute('x',x+7);label.setAttribute('y',y-5);
    if(x>560){label.setAttribute('x',x-6);label.setAttribute('text-anchor','end');}
    label.textContent=name;
    el('places').append(dot,label);
  }
  note.textContent='Regional basemap: Natural Earth. Airport detail: OpenStreetMap contributors. Runway geometry: FAA records. Desk display only.';
}
async function load() {
  const response = await fetch('/replay-data?'+recording, {cache:'no-store'});
  if (!response.ok) throw Error(await response.text());
  const flight=await response.json(), p=flight.points;
  if (!p.length) throw Error('No recorded positions.');
  el('title').textContent=flight.reg+' flight replay';
  el('csv').setAttribute('href','/replay.csv?'+recording);
  el('summary').textContent=flight.end+
    ' | '+p.length+' fixes | '+clock(Math.floor(p[p.length-1][2]/1000))+' recorded';
  const xFactor=Math.max(0.01,Math.cos(p[0][0]*Math.PI/180));
  const origin=p[0][1];
  const worldX=lon=>((lon-origin+540)%360-180)*xFactor;
  worldX.scale=xFactor;
  const coords=p.map(q=>[worldX(q[1]),q[0]]);
  const xs=coords.map(q=>q[0]), ys=coords.map(q=>q[1]);
  const minX=Math.min(...xs), maxX=Math.max(...xs), minY=Math.min(...ys), maxY=Math.max(...ys);
  const centerX=(minX+maxX)/2, centerY=(minY+maxY)/2;
  const scale=Math.min(582/Math.max(0.03,maxX-minX),302/Math.max(0.03,maxY-minY));
  const screenX=x=>320+(x-centerX)*scale,screenY=y=>180-(y-centerY)*scale;
  const xy=coords.map(q=>[screenX(q[0]),screenY(q[1])]);
  drawReplayMap(flight,worldX,screenX,screenY);
  const commands=xy.map(([x,y],i)=>(i===0||p[i][5]?'M':'L')+x.toFixed(1)+' '+y.toFixed(1));
  el('track').setAttribute('d',commands.join(' '));
  const seek=el('seek'), play=el('play');
  seek.max=p.length-1;
  play.disabled=p.length<=1;
  let timer=null;
  const stop=()=>{clearInterval(timer);timer=null;play.textContent='Play';};
  function frame() {
    const i=Number(seek.value), q=p[i], seconds=Math.floor(q[2]/1000);
    el('played').setAttribute('d',commands.slice(0,i+1).join(' '));
    el('position').setAttribute('cx',xy[i][0]);el('position').setAttribute('cy',xy[i][1]);
    el('index').textContent=(i+1)+' / '+p.length;
    el('time').textContent=(flight.utc ? new Date((flight.utc+seconds)*1000).toISOString().slice(0,19).replace('T',' ')+' UTC | ' : '')+
      'Elapsed '+clock(seconds)+(i>0&&q[5]?' | Track gap':'');
    el('stats').textContent='Barometric altitude '+(q[3]===null?'--':q[3]+' ft')+
      ' | Ground speed '+(q[4]===null?'--':q[4]+' kt');
  }
  seek.addEventListener('input',()=>{stop();frame();});
  play.addEventListener('click',()=>{
    if(timer!==null){stop();return;}
    if(seek.value===seek.max){seek.value=0;frame();}
    play.textContent='Pause';
    timer=setInterval(()=>{
      seek.value=Number(seek.value)+1;frame();
      if(seek.value===seek.max)stop();
    },250);
  });
  frame();
  el('player').hidden=false;
}
load().catch(err=>{el('summary').textContent=err.message;});
</script>
</html>
)HTML";
