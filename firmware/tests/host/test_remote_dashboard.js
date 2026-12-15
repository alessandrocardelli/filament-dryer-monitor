// HOST ONLY: validate actual inline :8081 dashboard script, command UI and
// same-origin POST design. No ESP32 or active heater.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const src=fs.readFileSync('firmware/LiveTelemetryServer.cpp','utf8');
const match=src.match(/static const char kLivePage\[\] = R"HTML\(([\s\S]*?)\)HTML";/);
assert.ok(match,'No actual dashboard markup found');
const html=match[1];
const script=html.match(/<script>([\s\S]*?)<\/script>/);
assert.ok(script,'Inline script missing');
new vm.Script(script[1],{filename:'remote-dashboard.js'});
const els={};
const get=id=>els[id]||(els[id]={value:'',textContent:'',disabled:false,style:{},handlers:{},
  addEventListener:function(type,fn){this.handlers[type]=fn;}});
const ctx=vm.createContext({
 document:{getElementById:get},
 TextEncoder, btoa,AbortController:class {constructor(){this.signal={}}abort(){}},
 setTimeout:()=>1,clearTimeout:()=>{},setInterval:()=>{},
 Date:{now:()=>1000},
 confirm:()=>false,
 fetch:()=>Promise.reject(Error('offline'))
});
vm.runInContext(script[1],ctx);
get('profile').value='2';get('profile').handlers.change();
assert.equal(get('temp').value,50);
assert.equal(get('duration').value,480);
get('temp').value='51';get('temp').handlers.input();
assert.equal(get('profile').value,'0'); // manual override
assert.match(html,/class="topbar"/);
assert.match(html,/class="metrics"/);
assert.match(html,/class="workspace"/);
assert.match(html,/@media\(max-width:750px\)/);
assert.match(html,/@media\(max-width:440px\)/);
assert.match(html,/name="viewport"/);
assert.match(html,/id="connectionDot"/);
assert.match(html,/id="historyLink"/);
assert.ok(html.length<17000,'Keep fixed ESP32 HTML lightweight');
for(const id of ['air','rh','ntc','heat','fan','cycle','profile',
  'temp','duration','save','stop','password','result','age'])
  assert.match(html,new RegExp('id="'+id+'"'),'Missing '+id);
assert.match(src,/stop\.uri="\/api\/stop"/);
assert.match(src,/set\.uri="\/api\/settings"/);
assert.doesNotMatch(src,/\.uri="\/api\/start"/);
assert.match(src,/Authorization/);
assert.match(src,/X-Dryer-Command/);
assert.match(src,/WiFi\.status\(\)!=WL_CONNECTED/);
assert.match(src,/!p->settingsPending && !p->stopPending/);
assert.match(src,/!p->authEnabled|!enabled/);
assert.match(src,/httpd_resp_set_status\(req,"409 Conflict"\)/);
assert.match(src,/RemoteControlPolicy::valid\(command\)/);
assert.match(src,/RemoteControlPolicy::canStop/);
assert.match(src,/p->stopPending=true/);
console.log('PASS authenticated LAN settings and STOP UI; no remote START, manual override, same-origin controls');

// The actual inline script must reproduce measured CSV psychrometrics.
const humidity=(t,rh,valid)=>vm.runInContext('humidityMetrics('+t+','+rh+','+valid+')',ctx);
let measured=humidity(49.23,32.65,true);
assert.ok(Math.abs(measured.ah-26.0707706)<0.0001);
assert.ok(Math.abs(measured.dew-28.4824632)<0.0001);
measured=humidity(18.95,56.09,true);
assert.ok(Math.abs(measured.ah-9.0933408)<0.0001);
assert.ok(Math.abs(measured.dew-9.9963821)<0.0001);
assert.equal(humidity(50,0,true).ah,0);
assert.equal(humidity(50,0,true).dew,null);
for(const args of [[50,101,true],[50,-1,true],[50,20,false],[NaN,20,true],[Infinity,20,true],[90,20,true]]){
 const invalid=humidity(...args);
 assert.equal(invalid.ah,null);assert.equal(invalid.dew,null);
}
console.log('PASS display-only absolute humidity and dew point, invalid/zero RH cases');
for(const id of ['ah','dew'])assert.match(html,new RegExp('id="'+id+'"'));
