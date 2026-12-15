// Desktop framebuffer capture of the actual firmware Ui::render().
#include <U8g2lib.h>
#include <array>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdint>

namespace fs = std::filesystem;
constexpr int W=128,H=64,N=W*H/8;
static uint8_t noHardware(u8x8_t *,uint8_t,uint8_t,void *) { return 1; }

// Same U8G2 methods and rasterizer; only measure/observe text in host mode.
// No alternative drawing implementation. Each probe restores the original
// framebuffer and draw color before the actual upstream drawUTF8 call.
class PreviewDisplay : public U8G2 {
 public:
  PreviewDisplay() {
    u8g2_Setup_ssd1309_i2c_128x64_noname0_f(getU8g2(),U8G2_R0,
                                              noHardware,noHardware);
    assert(getDisplayWidth()==W && getDisplayHeight()==H);
    assert(getBufferTileWidth()==16 && getBufferTileHeight()==8);
  }
  std::vector<std::string> issues;
  std::array<uint8_t,W*H> textPixels{}, outlinePixels{};
  std::string pending;
  static bool pixel(const uint8_t *buf,int x,int y) {
    return (buf[(y/8)*W+x]>>(y%8))&1;
  }
  void finishPending() {
    if(!pending.empty())issues.push_back("text omitted by layout: "+pending);
    pending.clear();
  }
  void resetAudit() { issues.clear();textPixels.fill(0);outlinePixels.fill(0);pending.clear(); }
  u8g2_uint_t getUTF8Width(const char *s) {
    if(!pending.empty() && pending!=s)finishPending();
    pending=s;
    return U8G2::getUTF8Width(s);
  }
  u8g2_uint_t drawUTF8(u8g2_uint_t x,u8g2_uint_t y,const char *s) {
    if(!pending.empty() && pending!=s)finishPending();
    pending.clear();
    // Render glyphs at a reference origin with ample vertical room.
    // The UI's bounded text fields ensure <=122 horizontal pixels.
    std::array<uint8_t,N> saved{};
    std::memcpy(saved.data(),getBufferPtr(),N);
    const auto color=getDrawColor();
    clearBuffer();setDrawColor(1);
    constexpr int ox=2,oy=32;
    U8G2::drawUTF8(ox,oy,s);
    bool outside=false,overlap=false,outlineOverlap=false,ink=false;
    for(int py=0;py<H;++py)for(int px=0;px<W;++px) {
      if(!pixel(getBufferPtr(),px,py))continue;
      ink=true;
      const int xx=int(x)+px-ox, yy=int(y)+py-oy;
      if(xx<0||xx>=W||yy<0||yy>=H){outside=true;continue;}
      if(textPixels[yy*W+xx])overlap=true;
      if(outlinePixels[yy*W+xx])outlineOverlap=true;
      textPixels[yy*W+xx]=1;
    }
    if(!ink && *s)issues.push_back(std::string("no glyph pixels: ")+s);
    if(outside)issues.push_back(std::string("text clipped: ")+s);
    if(overlap)issues.push_back(std::string("text ink overlap: ")+s);
    if(outlineOverlap)issues.push_back(std::string("text intersects outline: ")+s);
    if(U8G2::getUTF8Width(s)>W-ox)issues.push_back(std::string("probe may clip: ")+s);
    std::memcpy(getBufferPtr(),saved.data(),N);setDrawColor(color);
    return U8G2::drawUTF8(x,y,s);
  }
  // Instrument actual outline primitives as well; filled selection backgrounds
  // are intentionally excluded (inverted text is supposed to overlap them).
  template<class Draw> void outline(const char *kind,Draw draw) {
    std::array<uint8_t,N> saved{};
    std::memcpy(saved.data(),getBufferPtr(),N);
    const auto color=getDrawColor();
    clearBuffer();setDrawColor(1);draw();
    bool overlap=false;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)if(pixel(getBufferPtr(),x,y)) {
      if(textPixels[y*W+x])overlap=true;
      outlinePixels[y*W+x]=1;
    }
    if(overlap)issues.push_back(std::string("outline intersects text: ")+kind);
    std::memcpy(getBufferPtr(),saved.data(),N);setDrawColor(color);
    draw();
  }
  void drawHLine(u8g2_uint_t x,u8g2_uint_t y,u8g2_uint_t w) {
    outline("horizontal line",[&]{U8G2::drawHLine(x,y,w);});
  }
  void drawVLine(u8g2_uint_t x,u8g2_uint_t y,u8g2_uint_t h) {
    outline("vertical line",[&]{U8G2::drawVLine(x,y,h);});
  }
  void drawLine(u8g2_uint_t x,u8g2_uint_t y,u8g2_uint_t x2,u8g2_uint_t y2) {
    outline("line",[&]{U8G2::drawLine(x,y,x2,y2);});
  }
  void drawRFrame(u8g2_uint_t x,u8g2_uint_t y,u8g2_uint_t w,u8g2_uint_t h,u8g2_uint_t r) {
    outline("rounded frame",[&]{U8G2::drawRFrame(x,y,w,h,r);});
  }
  void drawFrame(u8g2_uint_t x,u8g2_uint_t y,u8g2_uint_t w,u8g2_uint_t h) {
    outline("frame",[&]{U8G2::drawFrame(x,y,w,h);});
  }
  void drawCircle(u8g2_uint_t x,u8g2_uint_t y,u8g2_uint_t r,uint8_t opt=U8G2_DRAW_ALL) {
    outline("circle",[&]{U8G2::drawCircle(x,y,r,opt);});
  }
};
// Substitution of the display reference type enables observation above.
// Ui.h's layout, glyph selection, drawing code and assets are unchanged.
#ifdef OLED_PREVIEW_AUDIT
#define U8G2 PreviewDisplay
#endif
#include "../../firmware/Ui.h"
#ifdef OLED_PREVIEW_AUDIT
#undef U8G2
#endif

struct Fixture {
  AppState state=AppState::Standby;
  SetupField setup=SetupField::Profile;
  SettingsField setting=SettingsField::BuzzerVolume;
  PersistentSettings settings{};
  SensorSnapshot sensor{};
  NtcSnapshot ntc{};
  uint32_t remaining=9420, boot=9000, cooling=0;
  uint8_t fan=0, phase=0, fault=0, wait=0;
  bool technical=false,locked=false,heat=false,csv=false,saveError=false;
  const char *ssid=nullptr,*password=nullptr,*ip="192.168.1.25";
  Fixture() {
    // Synthetic screen examples, NOT measurement records/operating approval.
    settings.cycle.targetTempC=50;settings.cycle.durationMinutes=480;
    settings.cycle.material=MaterialProfile::PLAPlus;
    settings.thermal.ntcRearmC=107;settings.thermal.ntcPauseC=112;
    settings.thermal.ntcFaultC=117;settings.thermal.airFaultC=60;
    sensor.valid=true;sensor.temperatureC=18.4f;sensor.humidityRh=32.8f;
    ntc.valid=true;ntc.sampled=true;ntc.fault=NtcFault::None;
    ntc.temperatureC=18.6f;ntc.resistanceOhms=134360.f;
  }
};

static void dump(PreviewDisplay &d,const fs::path &out,const std::string &name,
                 std::ofstream &report) {
  d.finishPending();
  auto *buffer=d.getBufferPtr();
  std::ofstream raw(out/(name+".bin"),std::ios::binary);
  raw.write(reinterpret_cast<const char*>(buffer),N);
  std::ofstream pgm(out/(name+".pgm"),std::ios::binary);
  pgm<<"P5\n128 64\n255\n";
  unsigned lit=0;
  for(int y=0;y<H;++y)for(int x=0;x<W;++x){
    bool on=PreviewDisplay::pixel(buffer,x,y);lit+=on;
    pgm.put(static_cast<char>(on?255:0));
  }
  assert(raw.good() && pgm.good() && lit>0 && lit<W*H);
  report<<name<<"\t"<<lit<<"\t"<<d.issues.size()<<"\n";
  std::cout<<"FRAME "<<name<<" pixels="<<lit<<" issues="<<d.issues.size()<<"\n";
  for(const auto &s:d.issues){ report<<"  "<<s<<"\n";std::cout<<"  "<<s<<"\n"; }
}

int main(int argc,char **argv) {
  if(argc!=2){std::cerr<<"usage: oled-preview OUTPUT_DIRECTORY\n";return 2;}
  fs::path out=argv[1];fs::create_directories(out);
  PreviewDisplay display;
  std::ofstream report(out/"layout-report.txt");
  report<<"Actual Ui.h + U8g2 2.36.19; synthetic inputs; 128x64\n";
  report<<"frame\tlit pixels\tlayout findings\n";
  unsigned count=0;
  auto capture=[&](const std::string &name,const Fixture &f){
    Ui ui(display);display.resetAudit();ui.begin(0);display.resetAudit();
    ui.render(10000,f.state,f.setup,f.setting,f.settings,f.sensor,f.ntc,
      f.remaining,f.fan,f.technical,f.boot,f.locked,f.heat,f.phase,0,f.fault,
      f.ssid,f.password,f.ip,f.cooling,f.csv,f.saveError,f.wait);
    dump(display,out,name,report);++count;
  };
  // Boot starts with a real Ui::begin() frame, then captures each root step.
  {
    Ui ui(display);display.resetAudit();ui.begin(0);
    dump(display,out,"boot-00",report);++count;
    for(unsigned i=1;i<=SLEWFORM_ROOT_STEPS;++i){
      auto t=AppConfig::kBootRootHoldMs+(i-1)*SLEWFORM_ROOT_STEP_MS;
      display.resetAudit();
      Fixture f;ui.render(t,AppState::Boot,f.setup,f.setting,f.settings,
        f.sensor,f.ntc,0,0,false,t);
      char name[16];std::snprintf(name,sizeof(name),"boot-%02u",i);
      dump(display,out,name,report);++count;
    }
    display.resetAudit();
    Fixture f;assert(ui.render(AppConfig::kBootWordmarkStartMs,AppState::Boot,
      f.setup,f.setting,f.settings,f.sensor,f.ntc,0,0,false,AppConfig::kBootWordmarkStartMs));
    dump(display,out,"boot-wordmark",report);++count;
  }
  // Verify every possible display value, not just 12:00 and typical samples.
  {
    auto &native=static_cast<U8G2&>(display);
    native.setFont(u8g2_font_logisoso16_tn);
    unsigned maxWidth=0;
    std::string widest;
    for(unsigned m=0;m<=720;++m){
      char value[8];
      std::snprintf(value,sizeof(value),"%02u:%02u",m/60,m%60);
      unsigned w=native.getUTF8Width(value);
      if(w>maxWidth){maxWidth=w;widest=value;}
      assert(w>0 && w<=55);
    }
    std::cout<<"PASS: 721 timer values fit 55px; maximum "<<maxWidth<<"px at "<<widest<<"\n";
    report<<"PASS: 721 timer values fit 55px; maximum "<<maxWidth<<"px at "<<widest<<"\n";
  }
  Fixture f;capture("standby",f);
  f.boot=AppConfig::kBootSplashMs;capture("firmware-id",f);
  f=Fixture{};f.ip=nullptr;capture("standby-offline",f);
  f.locked=true;capture("standby-locked",f);
  f.sensor.valid=false;capture("standby-invalid",f);
  f=Fixture{};f.sensor.temperatureC=-9.9f;f.sensor.humidityRh=100;capture("standby-edge",f);
  f=Fixture{};f.settings.cycle.material=MaterialProfile::Manual;f.settings.cycle.durationMinutes=720;
  capture("standby-manual",f);
  f.sensor.temperatureC=-40.0f;f.sensor.humidityRh=100;capture("standby-sensor-edge",f);
  f=Fixture{};f.ip=nullptr;f.ssid="FilamentDryer-ABCD";f.password="Ab3dE5fG";capture("wifi-setup",f);
  f=Fixture{};f.state=AppState::Setup;
  capture("setup-profile",f);f.setup=SetupField::Temperature;capture("setup-temp",f);
  f.setup=SetupField::Profile;f.settings.cycle.material=MaterialProfile::Manual;capture("setup-manual",f);
  f.setup=SetupField::Duration;f.settings.cycle.material=MaterialProfile::Manual;
  f.settings.cycle.durationMinutes=720;f.settings.cycle.targetTempC=55;capture("setup-duration-max",f);
  f=Fixture{};f.state=AppState::Settings;
  for(unsigned i=0;i<6;++i){f.setting=static_cast<SettingsField>(i);capture("settings-"+std::to_string(i+1),f);}
  f.settings.thermal.ntcPauseC=0;f.setting=SettingsField::NtcPause;capture("settings-unset",f);
  f=Fixture{};f.state=AppState::Drying;f.fan=100;f.heat=true;f.phase=2;
  f.sensor.temperatureC=49.2f;f.sensor.humidityRh=24.6f;f.ntc.temperatureC=106.4f;f.ntc.resistanceOhms=5154.4f;
  capture("drying",f);
  f.remaining=43200;f.settings.cycle.durationMinutes=720;capture("drying-12h",f);
  f.remaining=32340;capture("drying-0859",f);
  f.remaining=40260;capture("drying-1111",f);
  f.remaining=9420;f.settings.cycle.durationMinutes=480;
  f.heat=false;f.phase=1;capture("drying-prerun",f);
  f.phase=3;f.wait=3;capture("drying-air-wait",f);
  f.wait=2;capture("drying-ntc-wait",f);
  f.settings.cycle.material=MaterialProfile::Manual;f.remaining=1;capture("drying-manual-end",f);
  f.sensor.humidityRh=100;capture("drying-rh-max",f);
  f.sensor.valid=false;capture("drying-invalid",f);
  f.sensor.valid=true;f.sensor.humidityRh=24.6f;f.technical=true;capture("diagnostics",f);
  f.heat=true;f.wait=0;capture("diagnostics-heating",f);
  f.heat=false;f.wait=3;capture("diagnostics-air-wait",f);
  f=Fixture{};f.state=AppState::Complete;f.cooling=89;f.fan=100;capture("cooling-complete",f);
  f.state=AppState::Standby;capture("cooling-stop",f);
  f.state=AppState::Complete;f.cooling=0;f.fan=0;f.csv=true;capture("complete",f);
  f.csv=false;capture("complete-saving",f);
  f.saveError=true;capture("complete-error",f);
  f=Fixture{};f.state=AppState::Fault;f.cooling=45;f.fan=100;
  for(unsigned i=1;i<=8;++i){f.fault=i;capture("fault-"+std::to_string(i),f);}
  f.ntc.fault=NtcFault::OpenCircuit;f.fault=0;capture("fault-ntc-open",f);
  f.ntc.fault=NtcFault::ShortCircuit;capture("fault-ntc-short",f);
  f.ntc.fault=NtcFault::None;f.cooling=0;f.csv=true;capture("fault-cooled",f);
  std::cout<<"Rendered "<<count<<" actual framebuffers\n";
  report<<"TOTAL "<<count<<"\n";
  assert(count>=45);
}
