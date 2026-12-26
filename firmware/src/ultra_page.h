#pragma once
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ChatGPT Clock</title>
<style>
*{box-sizing:border-box}body{background:#0c1018;color:#eff3ff;font:16px system-ui;margin:0 auto;padding:20px;max-width:530px}
h1{letter-spacing:-1.5px}h2,summary{font-size:18px;font-weight:700;margin:18px 0 10px}
section,details,.card{background:#171e2b;border:1px solid #303b51;padding:14px;border-radius:18px;margin-bottom:12px}
summary{cursor:pointer;margin:0}details[open] summary{margin-bottom:16px}
label,.row,.choice{display:flex;align-items:center;justify-content:space-between;gap:10px}
label.field{flex-direction:column;align-items:stretch;gap:6px;margin:16px 0;min-width:0}
#hours .field{flex:1}
label{margin:10px 0}input,select,button{font:inherit;accent-color:#86aeff;max-width:100%}
input:not([type=radio],[type=checkbox],[type=color],[type=range]),select{padding:9px;border:1px solid #44516b;border-radius:9px;width:100%}
input[type=color]{border:0;background:none;width:60px;height:38px}
input[type=range]{width:100%;margin:0 0 12px}
button{cursor:pointer;border:0;border-radius:24px;background:#27385b;color:#c5dbff;padding:10px 15px;font-weight:600}
.primary{width:100%;background:#2056ee;color:white;margin-top:12px;padding:14px}
.card{display:block;flex:1;text-align:center;padding:7px;margin:0;cursor:pointer;min-width:0;font-weight:600}
.card:has(:checked){outline:2px solid #86aeff}
canvas{width:100%;border-radius:12px;margin-bottom:6px}
small{color:#b0bdd5}#msg:not(:empty){position:sticky;top:6px;padding:12px;background:#14254a;color:white;border-radius:12px;z-index:1}
html{color-scheme:dark}
input,select{background:#101726;color:#f2f6ff}
.choice{gap:8px}.card{font-size:14px;padding:5px 4px 9px}
.card input{margin:0;vertical-align:middle}
canvas{image-rendering:pixelated}
@media(max-width:380px){body{padding:12px}.card{font-size:13px}.card input{display:block;margin:0 auto 4px}}
</style>
<h1>ChatGPT Clock</h1><div id="msg" role="status"></div>
<section id="pair" hidden><p>Pair this browser with your clock.</p><button id="start">Show code on clock</button>
<label class="field">Code <input id="code" maxlength="6" autocomplete="off"></label><button id="connect">Pair</button></section>
<main hidden id="prefs">
<h2>Clock face</h2><div class="choice">
<label class="card"><canvas width="240" height="240" id="classic"></canvas><input type="radio" name="face" value="0"> Classic</label>
<label class="card"><canvas width="240" height="240" id="arcade"></canvas><input type="radio" name="face" value="1"> Arcade</label>
<label class="card"><canvas width="240" height="240" id="weather"></canvas><input type="radio" name="face" value="2"> Weather</label></div>
<section style="margin-top:14px">
<label class="field" for="weatherDelay">Switch to Weather after (minutes)
<input type="number" inputmode="numeric" required min="2" max="60" step="1" id="weatherDelay"></label>
<small>Wait 2 to 60 minutes after the last bridge contact on Classic or Arcade. Select Weather to keep it on all the time.</small>
</section>
<h2>Allowance colours</h2><section>
<div class="row"><small id="scope"></small><button id="reset">Reset</button></div>
<label>50-100% remaining<input type="color" id="c0"></label>
<label>20-49% remaining<input type="color" id="c1"></label>
<label>Below 20%<input type="color" id="c2"></label>
</section>
<h2>Brightness</h2><section>
<label for="day">Day <output id="dv"></output></label><input type="range" min="5" max="100" id="day">
<label for="night">Night <output id="nv"></output></label><input type="range" min="5" max="100" id="night">
<label>Sleep hours<input type="checkbox" id="sleep"></label>
<div id="hours"><div class="row"><label class="field">Start<select id="from"></select></label><label class="field">End<select id="to"></select></label></div></div>
</section>
<details id="weatherBox"><summary>Weather</summary>
<div class="row" role="radiogroup" aria-label="Weather">
<label><input type="radio" name="wxMode" id="on"> Enabled</label>
<label><input type="radio" name="wxMode" id="off"> Disabled</label></div>
<div id="wxFields">
<label class="field">OpenWeather API key<input type="password" id="key" autocomplete="off"></label>
<div class="row"><small id="verified"></small><button id="replace">Replace</button></div>
<label class="field">City<input id="city" placeholder="City or latitude,longitude"></label>
<div class="row"><small id="place"></small><button id="find">Find city</button></div>
<p id="wx" role="status"></p>
<p id="feedback" role="status" style="color:#ffda75"></p>
</div></details>
<details><summary>Time zone and Wi-Fi</summary>
<label class="field">Time zone<select id="zone"></select></label><label class="field">POSIX time zone<input id="tz" maxlength="48"></label>
<p id="network"></p><button id="wifi">Change Wi-Fi</button></details>
<button class="primary" id="save">Save changes</button></main>
<script>
const $=id=>document.getElementById(id),msg=s=>$('msg').textContent=s;
let token=localStorage.getItem('tok')||'',state,custom='',locationChoice='';
const defaults=[['#38e5c2','#ffd035','#ff4c48'],['#52e6cd','#b99aff','#ff6883']];
const face=()=>+document.querySelector('[name=face]:checked').value;
function preview(i){
 const ctx=$(['classic','arcade','weather'][i]).getContext('2d');
 const box=(x,y,w,h,c)=>{ctx.fillStyle=c;ctx.fillRect(x,y,w,h)};
 function title(t,x,y,n,c='white'){ctx.fillStyle=c;ctx.textAlign='center';ctx.font='900 '+n+'px system-ui';ctx.fillText(t,x,y)}
 if(i===2){
  box(0,0,240,240,'#000418');title('PC connected',120,23,16,'#52e6cd');title('8:42 AM',120,81,49);
  ctx.fillStyle='#ffda40';ctx.beginPath();ctx.arc(45,115,18,0,Math.PI*2);ctx.fill();
  box(24,132,64,12,'#afe3ff');box(32,122,48,12,'white');box(46,114,22,10,'white');
  title('-3\u00b0C',160,142,44);title('Next 24h  H 1  L -6 C',120,172,16,'#afe3ff');
  box(12,182,216,1,'#5878a0');title('Synced just now',120,201,14,'#afe3ff');title('5h 64%  Week 47%',120,231,21);return
 }
 box(0,0,240,240,i?'black':'#000910');
 if(!i){title('ChatGPT',120,49,26);box(119,85,2,127,'#34515a')}
 for(let k=0;k<2;k++){
  let n=k?47:64,c=custom?'#'+custom.slice(k*6,k*6+6):defaults[i][k],x=k?171:65,y=120*k;
  if(i){
   let v=parseInt(c.slice(1),16),ink=((v>>16)*299+(v>>8&255)*587+(v&255)*114)>117000?'black':'white';
   box(3,y+3,234,114,c);title(n,66,y+91,85,ink);
   title(k?'WEEKLY':'5-HOUR',182,y+73,20,ink);title(k?'2d 10h':'3h 0m',182,y+103,22,ink);
   box(165,y+18,34,19,ink);
   for(let d of [-1,1]){box(180+d*9,y+12,4,7,ink);box(180+d*7,y+24,5,5,c);box(180+d*20,y+29,6,5,ink)}
  }else{
   box(k?225:5,10,10,220,'#293744');box(k?225:5,230-n*2.2,10,n*2.2,c);
   title(k?'Weekly':'5-hour',x,103,18);title(k?'2d 10h':'3h 0m',x,136,22);title(n,x,206,64)
  }
 }
}
const colours=[$('c0'),$('c1'),$('c2')];
function render(){
 $('scope').textContent=custom?'Custom colours apply to Classic and Arcade.':'Classic and Arcade use their own defaults.';
 colours.forEach((el,i)=>el.value=custom?'#'+custom.slice(i*6,i*6+6):defaults[face()===1?1:0][i]);
 preview(0);preview(1);preview(2)
}
colours.forEach(el=>el.oninput=()=>{custom=colours.map(e=>e.value.slice(1)).join('');render()});
$('reset').onclick=()=>{custom='';render()};
document.querySelectorAll('[name=face]').forEach(el=>el.onchange=render);
function levels(){
 $('dv').value=$('day').value+'%';$('nv').value=$('night').value+'%';$('hours').hidden=!$('sleep').checked
}
$('day').oninput=$('night').oninput=$('sleep').onchange=levels;
for(let id of ['from','to'])for(let h=0;h<24;h++)$(id).add(new Option(String(h).padStart(2,'0')+':00',h));
for(let [name,v] of Object.entries({'Custom':'','Eastern (Toronto)':'EST5EDT,M3.2.0,M11.1.0','Central':'CST6CDT,M3.2.0,M11.1.0','Mountain':'MST7MDT,M3.2.0,M11.1.0','Pacific':'PST8PDT,M3.2.0,M11.1.0','UTC':'UTC0','Central Europe':'CET-1CEST,M3.5.0,M10.5.0/3','Eastern Europe':'EET-2EEST,M3.5.0/3,M10.5.0/4'}))$('zone').add(new Option(name,v));
$('zone').onchange=()=>{if($('zone').value)$('tz').value=$('zone').value};
$('tz').oninput=()=>$('zone').value='';
async function api(path,body){
 const r=await fetch('/api/'+path,{cache:'no-store',method:body===undefined?'GET':'POST',headers:{'X-Clock-Token':token},body:JSON.stringify(body)});
 if(r.status===401){token='';localStorage.removeItem('tok');$('prefs').hidden=true;$('pair').hidden=false}
 const j=await r.json().catch(()=>({}));
 if(!r.ok)throw Error(j.error||'Request failed ('+r.status+')');
 if(j.saved===false)throw Error('Applied temporarily. Could not save to flash.');
 return j
}
async function load(){
 $('pair').hidden=!!token;if(!token)return;
 state=await api('settings');$('weatherDelay').value=state.weatherDelay??5;custom=state.palette||'';
 document.querySelectorAll('[name=face]')[state.face===2?2:state.face===1?1:0].checked=true;
 [$('day').value,$('night').value]=state.bright.split('/');
 $('sleep').checked=state.night!=='off';
 [$('from').value,$('to').value]=(state.night==='off'?'23-7':state.night).split('-');
 $('tz').value=state.tz;$('zone').value=state.tz;if($('zone').selectedIndex<0)$('zone').value='';
 $('network').textContent='Wi-Fi: '+state.ssid;
 $('off').checked=state.wxEnabled==='0';$('on').checked=!$('off').checked;
 mode();showKey();showCity(state);statusLine(state);
 $('prefs').hidden=false;levels();render()
}
function mode(){$('wxFields').hidden=$('off').checked}
$('on').onchange=$('off').onchange=mode;
function cityName(c){
 return c.replace(/, ([A-Z]{2})$/,(_,code)=>{
  try{return ', '+new Intl.DisplayNames(['en'],{type:'region'}).of(code)}catch{return ', '+code}
 })
}
function showCity(s){
 $('city').value=cityName(s.city||'')||s.loc||'';
 $('city').readOnly=!!s.loc;
 $('place').textContent=s.loc||'';
 $('find').textContent=s.loc?'Change':'Find city'
}
function showKey(){
 $('key').readOnly=!!state.owm;
 $('key').placeholder=state.owm?'\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022'+state.keyEnd:'32-character key';
 $('replace').hidden=!state.owm
}
$('replace').onclick=()=>{
 $('key').readOnly=false;$('key').placeholder='New OpenWeather key';
 $('verified').textContent='';$('replace').hidden=true;$('key').focus()
};
function statusLine(s){
 const ok=s.wxCode===200 && s.wxAge>=0 && s.wxAge<60;
 $('verified').textContent=$('key').readOnly&&ok?'\u2713 Verified':'';
 $('verified').style.color='#63e6ae';
 $('wx').style.color=ok?'#63e6ae':'#ffda75';
 $('wx').textContent=!s.owm?'':!s.loc?'Choose a city.':s.wxEnabled==='0'?'Save changes to enable weather.':
 ok?'Weather updated '+(s.wxAge===0?'just now':s.wxAge+' min ago'):
 [401,403].includes(s.wxCode)?'OpenWeather rejected the key.':
 s.wxCode===429?'OpenWeather request limit reached.':
 s.wxCode===0?'Waiting for weather...':'Weather update failed. Check the connection.'
}
let checking=false;
async function refreshWeather(){
 if(checking||!$('weatherBox').open||$('off').checked||!token||document.hidden||$('save').disabled)return;
 checking=true;
 try{
  const s=await api('settings');
  if(s.keyEnd!==state.keyEnd||s.loc!==state.loc)return;
  statusLine(s);
  if($('city').readOnly&&!locationChoice&&s.city)showCity(s)
 }catch(e){feedback(e.message)}finally{checking=false}
}
$('weatherBox').ontoggle=refreshWeather;
setInterval(refreshWeather,30000);
function readKey(){
 const k=$('key').value.trim().toLowerCase();
 if(k && !/^[0-9a-f]{32}$/.test(k))throw Error('Enter a 32-character OpenWeather API key.');
 return k
}
const feedback=t=>$('feedback').textContent=t;
async function findCity(){
 const q=$('city').value.trim();
 if(!q)throw Error('Enter a city first.');
 if($('off').checked)throw Error('Uncheck Disable weather first.');
 const k=readKey();
 if(k){
  feedback('Saving key...');
  await api('settings',{owm:k});
  state=await api('settings');statusLine(state);
  if(!state.owm)throw Error('The clock did not confirm the key.');
  $('key').value='';showKey()
 }
 if(!state.owm)throw Error('Enter your OpenWeather key first.');
 feedback('Looking up location...');
 const coords=q.match(/^(-?\d+(?:\.\d+)?)\s*,\s*(-?\d+(?:\.\d+)?)$/);
 let r;
 if(coords){
  if(Math.abs(+coords[1])>90||Math.abs(+coords[2])>180)throw Error('Coordinates out of range.');
  r={name:'Coordinates',loc:(+coords[1]).toFixed(2)+','+(+coords[2]).toFixed(2)}
 }else r=await api('geocode?q='+encodeURIComponent(q),{});
 if(!r.loc || q!==$('city').value.trim())throw Error('Please repeat the search.');
 locationChoice=r.loc;
 $('city').dataset.name=coords?'':r.name+(r.country?', '+r.country:'');
 showCity({city:$('city').dataset.name,loc:r.loc});
 feedback('Location found. Select Save changes.')
}
function action(id,fn){$(id).onclick=async()=>{msg('');const weather=id==='find'||id==='save';
 if(weather){feedback('');$('find').disabled=$('save').disabled=true}
 $(id).disabled=true;try{await fn()}catch(e){msg(e.message);if(weather)feedback(e.message)}finally{$(id).disabled=false;if(weather)$('find').disabled=$('save').disabled=false}}}
action('start',async()=>{await api('pair/start',{});msg('Enter the code on the clock.')});
action('connect',async()=>{token=(await api('pair',{code:$('code').value.trim().toUpperCase()})).token;localStorage.setItem('tok',token);await load()});
action('wifi',async()=>{if(confirm('Open Wi-Fi setup for 10 minutes?')){await api('wifi-setup',{});msg('Follow the instructions on the clock.')}});
$('city').oninput=()=>{locationChoice='';$('place').textContent=state.loc};
action('find',async()=>{
 if(!$('city').readOnly)return findCity();
 locationChoice='';$('city').readOnly=false;$('city').value='';$('place').textContent='';
 $('find').textContent='Find city';$('city').focus()
});
$('city').onkeydown=e=>{if(e.key==='Enter')$('find').click()};
$('key').oninput=()=>{locationChoice='';feedback('')};
action('save',async()=>{
 if($('sleep').checked && $('from').value===$('to').value)throw Error('Choose different sleep times.');
 if(!$('weatherDelay').reportValidity())return;
 let b={weatherDelay:$('weatherDelay').value,face:String(face()),palette:custom,bright:$('day').value+'/'+$('night').value,night:$('sleep').checked?$('from').value+'-'+$('to').value:'off',tz:$('tz').value.trim()};
 b.wxEnabled=$('off').checked?'0':'1';if(!$('off').checked){
 if(!$('city').readOnly&&$('city').value.trim()&&!locationChoice)await findCity();
 if(readKey())b.owm=readKey();
 if(locationChoice){b.loc=locationChoice;b.city=$('city').dataset.name||''}}
 for(let k of Object.keys(b))if(k!=='owm' && String(state[k])===b[k])delete b[k];
 if(Object.keys(b).length)await api('settings',b);
 $('key').value=$('city').value=locationChoice='';$('off').checked=false;
 await load();msg('Changes saved.');feedback('');setTimeout(refreshWeather,6000)
});
load().catch(e=>msg(e.message));
</script>)HTML";
