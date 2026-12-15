// Run on Linux Actions: node firmware/tests/host/test_web_freshness.js
// Isolate inline dashboard JS from the actual NetworkService.h source.
// No ESP32, GPIO, physical heat or live network.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const header=fs.readFileSync('firmware/NetworkService.h','utf8');
const script=header.match(/<script>([\s\S]*?)<\/script>/);
assert.ok(script, 'dashboard inline script must exist');
const text=script[1];
new vm.Script(text, {filename:'dashboard-inline.js'}); // syntax validation
const el={};
const element=id=>el[id]||(el[id]={textContent:'OFF',getContext:()=>({})});
const fakeNow={value:5000};
const ctx=vm.createContext({
  document:{getElementById:element},
  window:{location:{protocol:'http:',hostname:'filament-dryer.local'}},
  Date:{now:()=>fakeNow.value},
  setTimeout:()=>1,
  clearTimeout:()=>{},
  setInterval:()=>{},
  AbortController:class {constructor(){this.signal={}}abort(){}},
  fetch:()=>Promise.reject(new Error('offline'))
});
// Initialize only the functions, not the auto-calling polling at the end.
const noAuto=text.replace(/status\(\);history\(\);events\(\);[\s\S]*$/, '');
vm.runInContext(noAuto,ctx);
function label(data){return vm.runInContext('phaseLabel('+JSON.stringify(data)+')',ctx)}
assert.equal(label({phase:4,pulses:4,pulse_goal:4}),'Raffreddamento');
assert.equal(label({phase:2,pulses:3,pulse_goal:4}),'Riscaldamento · impulso 4 di 4');
assert.equal(label({phase:3,pulses:2,pulse_goal:4}),'Pausa dopo impulso 2 di 4');
assert.equal(label({phase:5,pulses:4,pulse_goal:4}),'Test completato');
assert.equal(label({phase:6,pulses:4,pulse_goal:4}),'Test interrotto');
vm.runInContext('statusReceivedAt=1000;refreshTelemetryAge()',ctx);
assert.equal(element('heat').textContent,'NON AGGIORNATO');
assert.match(element('net').textContent,/Telemetria sospesa/);
fakeNow.value=1100;
element('heat').textContent='OFF';
vm.runInContext('refreshTelemetryAge()',ctx);
assert.equal(element('heat').textContent,'OFF'); // fresh response still allowed
assert.match(header,/server_\.sendHeader\("Cache-Control", "no-store, no-cache, must-revalidate"\)/);
assert.match(header,/8081\/api\/status/);
// The detailed page uses the approved visual design of the :8081 panel.
// Preserve all runtime IDs, the existing canvas and actual download routes.
assert.match(header,/class="topbar"/);
assert.match(header,/class="metrics"/);
assert.match(header,/class="chartwrap"/);
assert.match(header,/@media\(max-width:750px\)/);
assert.match(header,/@media\(max-width:440px\)/);
assert.match(header,/<canvas id="trend"[^>]*width="850" height="220"/);
assert.match(header,/id="rows"/);
assert.match(header,/id="events"/);
assert.match(header,/id="ver"/);
assert.match(header,/id="phase"/);
assert.match(header,/id="fastdash"/);
assert.match(header,/href="\/api\/history.csv"/);
assert.match(header,/href="\/api\/last-test.csv"/);
assert.match(header,/href="\/ota"/);
assert.match(header,/if\(trialActive\)return/);
assert.match(header,/setInterval\(history,4000\)/);
assert.match(header,/setInterval\(events,2000\)/);
assert.match(header,/g\.strokeStyle='#087b80'/);
assert.match(header,/server_\.on\("\/api\/history.csv"/);
assert.match(header,/server_\.on\("\/api\/last-test.csv"/);
assert.match(header,/server_\.on\("\/ota", HTTP_GET/);
assert.match(header,/log_truncated/);
assert.match(element('fastdash').href,/8081/);
assert.match(header,/if \(\(permitHttp \|\| uploadActive_\) && !ideOtaBusy_\)/);
console.log('PASS: web source JS parses; phase labels, stale OFF and HTML no-cache verified');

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

// Time axis is elapsed milliseconds, not sample index; preserve invalid gaps.
const points=vm.runInContext('historyPoints([["1000","49.23","32.65","5000","1"],["61000","50","30","5000","0"],["181000","50","25","5000","1"]],"ah")',ctx);
assert.equal(points[0].time,0);assert.equal(points[1].time,1);
assert.equal(points[1].value,null);assert.equal(points[2].time,3);
assert.ok(Number.isFinite(points[2].value));
assert.equal(element('ah').textContent,'--');assert.equal(element('dew').textContent,'--');
assert.match(header,/id="trendMetric"/);

// Keep the diagnostic select visually consistent with the main form.
const livePage=fs.readFileSync('firmware/LiveTelemetryServer.cpp','utf8');
const fieldCss=livePage.match(/\.field\{[\s\S]*?(?=\.field-row\{)/)[0].trim();
assert.ok(header.includes(fieldCss),'Diagnostic form must share main dashboard field styles');
assert.match(header,/<label class="field trend-field" for="trendMetric">Grandezza\s*<select id="trendMetric" onchange="renderHistory\(\)">/);
assert.match(header,/\.trend-field\{max-width:340px\}/);
assert.match(header,/<option value="dew">Punto di rugiada \(°C\)<\/option><\/select><\/label>/);
