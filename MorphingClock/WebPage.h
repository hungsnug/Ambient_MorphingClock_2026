// The settings page, stored in flash. Talks to the /api endpoints in WebUI.cpp.
#pragma once
#include <pgmspace.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Morphing Clock</title>
<style>
:root{--bg:#0c0e12;--card:#161a21;--ink:#e8ecf2;--mute:#8a94a6;--line:#262c36;--acc:#3d6bff}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,sans-serif}
header{padding:18px 16px 8px;max-width:720px;margin:auto}h1{font-size:24px;margin:0}
.stat{color:var(--mute);font-size:14px;font-variant-numeric:tabular-nums}
main{max-width:720px;margin:auto;padding:0 12px 96px}
section{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px 16px;margin:12px 0}
h2{font-size:17px;margin:0 0 8px}
label{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:8px 0;border-top:1px solid var(--line)}
label:first-of-type{border-top:0}label span{flex:1}small{display:block;color:var(--mute);font-size:13px}
input,select,button{font:inherit;color:var(--ink);background:#0f1217;border:1px solid var(--line);border-radius:8px;min-height:40px;padding:6px 10px}
input[type=checkbox]{width:22px;height:22px;min-height:0;accent-color:var(--acc)}
input[type=number]{width:96px}input[type=range]{width:160px;padding:0}
select,input[type=text],input[type=password]{max-width:220px;width:100%}
button{background:var(--acc);border-color:var(--acc);cursor:pointer;font-weight:600}
button.sec{background:transparent;color:var(--ink);border-color:var(--line)}
h2+.col{border-top:0}.col{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:8px 0;border-top:1px solid var(--line)}.col>span{flex:1}
.sw{display:grid;grid-template-columns:repeat(5,34px);gap:8px}
.sw button{width:34px;height:34px;min-height:0;padding:0;border:1px solid #0006;border-radius:50%}
.sw button[aria-pressed=true]{outline:3px solid var(--ink);outline-offset:2px}
.row{display:flex;gap:8px;flex-wrap:wrap;margin-top:8px}
.bar{position:fixed;left:0;right:0;bottom:0;background:#0c0e12ee;border-top:1px solid var(--line);padding:10px;display:flex;justify-content:center;gap:12px;align-items:center}
#msg{color:var(--mute);font-size:14px}.big{font-size:28px;font-variant-numeric:tabular-nums}
:focus-visible{outline:2px solid var(--acc);outline-offset:2px}
</style></head><body>
<header><h1>Morphing Clock</h1><div class="stat" id="st">Loading…</div></header>
<main>
<section><h2>Clock</h2>
<label><span>Time zone<small>Daylight saving is handled automatically</small></span><select id="tzSel"></select></label>
<label id="tzRow"><span>Custom time zone<small>POSIX format, e.g. &lt;+07&gt;-7</small></span><input type="text" id="tz"></label>
<label><span>24-hour clock</span><input type="checkbox" id="h24"></label>
<label><span>Leading zero in 12-hour mode<small>09:30 instead of 9:30</small></span><input type="checkbox" id="hourLeadingZero"></label>
<label><span>Blinking colon</span><input type="checkbox" id="colonBlink"></label>
</section>
<section><h2>Animation and colour</h2>
<label><span>Morph style<small>Classic = Hari's original animation. Flow = pixels glide to their new place.</small></span>
<select id="style"><option value="0">Classic</option><option value="1">Flow</option></select></label>
<label><span>Frame time<small>ms per animation step (original: 30)</small></span><input type="number" id="frameMs" min="10" max="120"></label>
<label><span>Flow length<small>frames per flow morph</small></span><input type="number" id="flowFrames" min="2" max="30"></label>
<label><span>Colour theme</span><select id="theme"><option value="0">Solid</option><option value="1">Gradient</option><option value="2">Rainbow (moving)</option><option value="3">Day cycle (follows the time of day)</option></select></label>
<div class="col"><span>Colour<small>Picking one turns off Rainbow and Day cycle</small></span><div class="sw" data-for="color1"></div><input type="hidden" id="color1"></div>
<div class="col" id="c2Row"><span>Second colour<small>bottom of the gradient</small></span><div class="sw" data-for="color2"></div><input type="hidden" id="color2"></div>
<label><span>Rainbow sweep at the top of each hour</span><input type="checkbox" id="hourlyFlourish"></label>
</section>
<section><h2>Row colours</h2>
<div class="col"><span>Top row<small>temperature and humidity</small></span><div class="sw" data-for="topColor"></div><input type="hidden" id="topColor"></div>
<div class="col"><span>Weekday<small>THU 2, THU 3 &hellip; CN</small></span><div class="sw" data-for="dayColor"></div><input type="hidden" id="dayColor"></div>
<div class="col"><span>Bottom row<small>date</small></span><div class="sw" data-for="dateColor"></div><input type="hidden" id="dateColor"></div>
</section>
<section><h2>Brightness</h2>
<label><span>Automatic (light sensor on A0)</span><input type="checkbox" id="autoBright"></label>
<label><span>Manual brightness</span><input type="range" id="manualBright" min="1" max="255"></label>
<label><span>Auto: darkest</span><input type="range" id="minBright" min="1" max="255"></label>
<label><span>Auto: brightest</span><input type="range" id="maxBright" min="1" max="255"></label>
<label><span>Sensor reading now<small>Dark point <b id="rd"></b>, bright point <b id="rb"></b></small></span><span class="big" id="lightNow">–</span></label>
<div class="row"><button class="sec" onclick="cal('dark')">Room is dark: save as dark point</button><button class="sec" onclick="cal('bright')">Room is bright: save as bright point</button></div>
</section>
<section><h2>Night mode</h2>
<label><span>Enabled</span><input type="checkbox" id="nightOn"></label>
<label><span>From</span><input type="time" id="nightStart"></label>
<label><span>Until</span><input type="time" id="nightEnd"></label>
<label><span>Night brightness</span><input type="range" id="nightBright" min="1" max="255"></label>
<label><span>Red at night<small>easier on the eyes in a dark bedroom</small></span><input type="checkbox" id="nightRed"></label>
</section>
<section><h2>Weather</h2>
<label><span>Latitude</span><input type="number" id="lat" step="0.0001" min="-90" max="90"></label>
<label><span>Longitude</span><input type="number" id="lon" step="0.0001" min="-180" max="180"></label>
<label><span>Fahrenheit</span><input type="checkbox" id="fahrenheit"></label>
<small>Data from Open-Meteo.com, updated every 15 minutes.</small>
</section>
<section><h2>Countdown timer</h2>
<div class="row"><input type="number" id="tMin" min="0" max="5999" value="5" aria-label="Minutes"><span style="align-self:center">min</span>
<input type="number" id="tSec" min="0" max="59" value="0" aria-label="Seconds"><span style="align-self:center">s</span>
<button onclick="timer()">Start</button><button class="sec" onclick="post('/api/timer?stop=1')">Stop</button></div>
</section>
<section><h2>System</h2>
<label><span>Name on the network<small>http://<b id="hn"></b>.local. Restart after changing.</small></span><input type="text" id="hostname" maxlength="31"></label>
<label><span>Update password<small id="pwHint">Protects firmware updates. Restart after changing.</small></span><input type="password" id="otaPass" maxlength="31" placeholder="unchanged"></label>
<div class="row"><a href="/update"><button class="sec" type="button">Upload firmware</button></a><button class="sec" onclick="if(confirmBox())post('/api/restart')">Restart clock</button></div>
</section>
</main>
<div class="bar"><span id="msg"></span><button onclick="save()">Save</button></div>
<script>
{
const Z=[["Vietnam, Thailand, Jakarta (UTC+7)","<+07>-7"],["Singapore, Malaysia, Philippines, China (UTC+8)","<+08>-8"],["Japan, Korea (UTC+9)","JST-9"],["India (UTC+5:30)","IST-5:30"],["Dubai (UTC+4)","<+04>-4"],["UK, Ireland, Portugal","GMT0BST,M3.5.0/1,M10.5.0"],["Central Europe","CET-1CEST,M3.5.0,M10.5.0/3"],["Eastern Europe","EET-2EEST,M3.5.0/3,M10.5.0/4"],["US Eastern","EST5EDT,M3.2.0,M11.1.0"],["US Central","CST6CDT,M3.2.0,M11.1.0"],["US Mountain","MST7MDT,M3.2.0,M11.1.0"],["US Pacific","PST8PDT,M3.2.0,M11.1.0"],["Sydney, Melbourne","AEST-10AEDT,M10.1.0,M4.1.0/3"],["UTC","UTC0"],["Custom…",""]];
const $=id=>document.getElementById(id);
const sel=$('tzSel');sel.innerHTML=Z.map((z,i)=>`<option value="${i}">${z[0]}</option>`).join('');
const BOOL=['h24','hourLeadingZero','colonBlink','hourlyFlourish','autoBright','nightOn','nightRed','fahrenheit'];
const NUM=['style','frameMs','flowFrames','theme','manualBright','minBright','maxBright','nightBright','lat','lon'];
const STR=['tz','hostname','color1','color2','topColor','dayColor','dateColor'];
const hm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const mins=s=>{const[a,b]=s.split(':').map(Number);return a*60+b};
const COL=[['Red','#ff0000'],['Orange','#ff6000'],['Yellow','#ffc000'],['Green','#00ff00'],['Cyan','#00ffff'],['Blue','#0000ff'],['Purple','#8000ff'],['Pink','#ff0080'],['Warm white','#ffb060'],['White','#ffffff']];
const XTRA=[['Amber','#ff8c00'],['Golden white','#ffb400'],['Lime','#80ff00']];
const SW=document.querySelectorAll('.sw');
SW.forEach(d=>COL.concat(XTRA).forEach(([n,c])=>{const b=document.createElement('button');b.type='button';b.title=n;b.setAttribute('aria-label',n);b.dataset.c=c;b.style.background=c;if(XTRA.some(z=>z[1]===c))b.style.display='none';
b.onclick=()=>{$(d.dataset.for).value=c;if(d.dataset.for==='color1'&&$('theme').value>1)$('theme').value=0;showCol();msg('Press Save to keep it')};d.append(b)}));
function noBlue(on){if(on)SW.forEach(d=>{if(d.dataset.for==='color1'||d.dataset.for==='color2')d.querySelectorAll('button').forEach(b=>b.style.display=b.dataset.c.endsWith('00')?'':'none')})}
function showCol(){const th=$('theme').value;$('c2Row').style.display=th==='1'?'':'none';
SW.forEach(d=>{const off=d.dataset.for==='color1'&&th>1;d.querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',!off&&b.dataset.c===$(d.dataset.for).value.toLowerCase()))})}
$('theme').onchange=showCol;
let S={};
function msg(t){$('msg').textContent=t}
function showTz(){const i=Z.findIndex(z=>z[1]===S.tz);sel.value=i<0?Z.length-1:i;$('tzRow').style.display=i<0?'':'none'}
function fill(s){S=s;BOOL.forEach(k=>$(k).checked=!!s[k]);NUM.concat(STR).forEach(k=>$(k).value=s[k]);
$('nightStart').value=hm(s.nightStart);$('nightEnd').value=hm(s.nightEnd);$('rd').textContent=s.rawDark;$('rb').textContent=s.rawBright;
$('hn').textContent=s.hostname;$('otaPass').value='';$('pwHint').textContent=s.otaPassSet?'A password is set. Leave empty to keep it.':'No password set: anyone on your WiFi can update the firmware.';showTz();noBlue(s.digitsNoBlue);showCol()}
sel.onchange=()=>{const z=Z[sel.value];if(z[1]){$('tz').value=z[1];$('tzRow').style.display='none'}else $('tzRow').style.display=''};
async function api(u,o){const r=await fetch(u,o);if(!r.ok)throw new Error(await r.text());return r.json()}
async function post(u){try{await api(u,{method:'POST'});msg('Done')}catch(e){msg(e.message)}}
async function save(){const o={};BOOL.forEach(k=>o[k]=$(k).checked);NUM.forEach(k=>o[k]=Number($(k).value));STR.forEach(k=>o[k]=$(k).value.trim());
o.nightStart=mins($('nightStart').value||'22:00');o.nightEnd=mins($('nightEnd').value||'06:30');if($('otaPass').value)o.otaPass=$('otaPass').value;
msg('Saving…');try{fill(await api('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)}));msg('Saved')}catch(e){msg('Not saved: '+e.message)}}
async function cal(p){try{fill(await api('/api/calibrate?point='+p,{method:'POST'}));msg('Saved '+p+' point')}catch(e){msg(e.message)}}
function timer(){const s=Number($('tMin').value)*60+Number($('tSec').value);if(s>0)post('/api/timer?seconds='+s)}
window.confirmBox=()=>confirm('Restart the clock?');
window.post=post;window.save=save;window.cal=cal;window.timer=timer;
async function tick(){try{const s=await api('/api/status');$('lightNow').textContent=s.light;
const w=s.weather.valid?` · ${Math.round(s.weather.temp)}°`:'';const t=s.timer.running?` · timer ${hm(Math.floor(s.timer.remaining/60))}:${String(s.timer.remaining%60).padStart(2,'0')}`:'';
$('st').textContent=`${s.time}${w}${t} · brightness ${s.brightness} · WiFi ${s.ssid} ${s.rssi} dBm · v${s.version}`}catch(e){$('st').textContent='Clock not reachable'}}
api('/api/settings').then(fill).catch(e=>msg(e.message));tick();setInterval(tick,2000);
}
</script></body></html>)HTML";
