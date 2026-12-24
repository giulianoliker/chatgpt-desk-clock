#pragma once
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ChatGPT Clock</title>
<style>
*{box-sizing:border-box}body{background:#f5f6fa;color:#151826;font:16px system-ui;margin:0 auto;padding:20px;max-width:530px}
h1{letter-spacing:-1.5px}h2,summary{font-size:18px;font-weight:700;margin:18px 0 10px}
section,details,.card{background:white;border:1px solid #dde0ea;padding:14px;border-radius:18px;margin-bottom:12px}
summary{cursor:pointer;margin:0}details[open] summary{margin-bottom:16px}
label,.row,.choice{display:flex;align-items:center;justify-content:space-between;gap:10px}
label{margin:10px 0}input,select,button{font:inherit;accent-color:#235afa;max-width:100%}
input:not([type=radio],[type=checkbox],[type=color],[type=range]),select{padding:9px;border:1px solid #bcc4d4;border-radius:9px;width:100%}
input[type=color]{border:0;background:none;width:60px;height:38px}
input[type=range]{width:100%;margin:0 0 12px}
button{cursor:pointer;border:0;border-radius:24px;background:#e9efff;color:#1447c7;padding:10px 15px;font-weight:600}
.primary{width:100%;background:#2056ee;color:white;margin-top:12px;padding:14px}
.card{display:block;flex:1;text-align:center;padding:7px;margin:0;cursor:pointer;min-width:0;font-weight:600}
.card:has(:checked){outline:2px solid #2056ee}
canvas{width:100%;border-radius:12px;margin-bottom:6px}
small{color:#56627b}#msg:not(:empty){position:sticky;top:6px;padding:12px;background:#14254a;color:white;border-radius:12px;z-index:1}
</style>
<h1>ChatGPT Clock</h1><div id="msg" role="status"></div>
<section id="pair" hidden><p>Pair this browser with your clock.</p><button id="start">Show code on clock</button>
<label>Code <input id="code" maxlength="6" autocomplete="off"></label><button id="connect">Pair</button></section>
<main hidden id="prefs">
<h2>Clock face</h2><div class="choice">
<label class="card"><canvas width="240" height="240" id="classic"></canvas><input type="radio" name="face" value="0"> Classic</label>
<label class="card"><canvas width="240" height="240" id="arcade"></canvas><input type="radio" name="face" value="1"> Arcade</label></div>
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
<div id="hours"><div class="row"><select id="from" aria-label="Start"></select> to <select id="to" aria-label="End"></select></div></div>
</section>
<details><summary>Weather</summary><small id="wx"></small>
<label>OpenWeather key<input type="password" id="key" autocomplete="off"></label>
<label>Disable weather<input type="checkbox" id="off"></label>
<label>City<input id="city"></label><button id="find">Find city</button><p id="place"></p>
<small>Save a new key before looking up a city.</small></details>
<details><summary>Time zone and Wi-Fi</summary>
<label>Time zone<select id="zone"></select></label><label>POSIX time zone<input id="tz" maxlength="48"></label>
<p id="network"></p><button id="wifi">Change Wi-Fi</button></details>
<button class="primary" id="save">Save changes</button></main>
<script>
const $=id=>document.getElementById(id),msg=s=>$('msg').textContent=s;
let token=localStorage.getItem('tok')||'',state,custom='',locationChoice='';
const defaults=[['#38e5c2','#ffd035','#ff4c48'],['#52e6cd','#b99aff','#ff6883']];
const face=()=>+document.querySelector('[name=face]:checked').value;
function preview(i){
 const ctx=$(i?'arcade':'classic').getContext('2d');
 const box=(x,y,w,h,c)=>{ctx.fillStyle=c;ctx.fillRect(x,y,w,h)};
 function title(t,x,y,n,c='white'){ctx.fillStyle=c;ctx.textAlign='center';ctx.font='900 '+n+'px system-ui';ctx.fillText(t,x,y)}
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
 $('scope').textContent=custom?'Custom colours apply to both faces.':'Each face uses its own defaults.';
 colours.forEach((el,i)=>el.value=custom?'#'+custom.slice(i*6,i*6+6):defaults[face()][i]);
 preview(0);preview(1)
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
 state=await api('settings');custom=state.palette||'';
 document.querySelectorAll('[name=face]')[state.face===1?1:0].checked=true;
 [$('day').value,$('night').value]=state.bright.split('/');
 $('sleep').checked=state.night!=='off';
 [$('from').value,$('to').value]=(state.night==='off'?'23-7':state.night).split('-');
 $('tz').value=state.tz;$('zone').value=state.tz;if($('zone').selectedIndex<0)$('zone').value='';
 $('network').textContent='Wi-Fi: '+state.ssid;
 $('wx').textContent=state.owm?'Key saved':'No key saved';$('place').textContent=state.loc;
 $('prefs').hidden=false;levels();render()
}
function action(id,fn){$(id).onclick=async()=>{msg('');$(id).disabled=true;try{await fn()}catch(e){msg(e.message)}finally{$(id).disabled=false}}}
action('start',async()=>{await api('pair/start',{});msg('Enter the code on the clock.')});
action('connect',async()=>{token=(await api('pair',{code:$('code').value.trim().toUpperCase()})).token;localStorage.setItem('tok',token);await load()});
action('wifi',async()=>{if(confirm('Open Wi-Fi setup for 10 minutes?')){await api('wifi-setup',{});msg('Follow the instructions on the clock.')}});
$('city').oninput=()=>{locationChoice='';$('place').textContent=state.loc};
action('find',async()=>{let r=await api('geocode?q='+encodeURIComponent($('city').value),{});locationChoice=r.loc;$('place').textContent=r.name+' '+r.loc});
action('save',async()=>{
 if($('sleep').checked && $('from').value===$('to').value)throw Error('Choose different sleep times.');
 let b={face:String(face()),palette:custom,bright:$('day').value+'/'+$('night').value,night:$('sleep').checked?$('from').value+'-'+$('to').value:'off',tz:$('tz').value.trim()};
 if($('off').checked){b.owm='';b.loc=''}else{
 if($('key').value.trim())b.owm=$('key').value.trim();
 if(locationChoice)b.loc=locationChoice}
 for(let k of Object.keys(b))if(k!=='owm' && String(state[k])===b[k])delete b[k];
 if(Object.keys(b).length)await api('settings',b);
 $('key').value=$('city').value=locationChoice='';$('off').checked=false;
 await load();msg('Changes saved.')
});
load().catch(e=>msg(e.message));
</script>)HTML";
