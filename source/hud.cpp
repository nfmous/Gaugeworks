#define NOMINMAX
#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cmath>
#include <complex>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <future>
#include <map>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>
#include <vise.h>
#include <windows.h>
#include <process.h>
#include "padguard.hpp"
#include "canvasapi.h"
using namespace std;
namespace fs = std::filesystem;
namespace {
struct Setting {
  const char *group, *name;
  double initial, lo, hi, step;
  const char *help;
};
#define G(k, d, l, h, s, t) {group, #k, d, l, h, s, t},
#define B(k, d) G(k, d, 0, 1, 1, "0 off / 1 on")
#define C(k, d) G(k, d, 0, 16777215, 1, "#RRGGBB")
// clang-format off
#define group "General"
constexpr Setting schema[]={
B(Enabled,1)
G(Units,0,0,1,1,"0 MPH / 1 KM/H")
G(fSpeedMultiplier,1,.5,2,.05,"display only")
G(Deadzone,.16,0,1,.02,"m/s")
B(SteadyZero,1)
G(MenuKey,117,1,254,1,"Windows VK decimal F6")
G(ReloadKey,120,0,254,1,"Windows VK decimal F9 / 0 none")
G(PreviewKey,80,0,254,1,"Windows VK decimal P, while the menu is open / 0 none")
G(PadMenu,1,0,3,1,"0 off / 1 both sticks / 2 LB+RB+Down / 3 hold View")
B(FadeStopped,0)
G(Delay,3,0,60,.5,"seconds stopped")
G(Duration,.6,.05,10,.05,"seconds to fade")
G(MakeRoom,1,0,2,1,"hide for the phone, calls and on-screen messages: 0 off / 1 when they overlap / 2 always")
G(SpeedCurve,2,0,2,1,"0 raw / 1 game top speeds / 2 real-car top speeds")
B(Beneath,0)
B(HidePaused,1)
B(CheckForUpdates,1)
G(Language,0,0,3,1,"0 English / 1 Simplified Chinese / 2 French / 3 Spanish")

#undef group
#define group "Layout"
G(Anchor,3,0,4,1,"0 TL 1 TR 2 BL 3 BR 4 center")
G(X,0,-3000,3000,5,"virtual px right")
G(Y,0,-1500,1500,5,"virtual px down")
G(MarginX,45,0,500,5,"virtual px")
G(MarginY,35,0,500,5,"virtual px")
G(Scale,1,.25,3,.05,"uniform")
G(Opacity,1,0,1,.05,"alpha")
G(Font,0,0,9,1,"0 original 1 vice script 2 neon tube 3 comic book 4 executive 5 autobahn 6 supercar 7 digital dash 8 muscle 9 grand tourer")
G(SpeedFont,0,0,10,1,"0 same as Font / 1 original 2 vice script and so on, one more than in Font")
G(UnitFont,0,0,10,1,"0 same as Font / otherwise as SpeedFont")
G(RpmFont,0,0,10,1,"0 same as Font / otherwise as SpeedFont")
G(InfoFont,0,0,10,1,"0 same as Font / otherwise as SpeedFont")
G(SpeedSize,80,30,110,1,"px")
G(Stroke,2.6,1,8,.2,"digit weight px")
B(Italic,1)
G(Tracking,-5,-8,10,1,"digit spacing px")
G(UnitSize,44,8,64,1,"px")
G(UnitSpacing,3,0,8,1,"px")
G(UnitX,225,-400,700,1,"baseline x")
G(UnitY,78,-300,400,1,"baseline y")
B(UnitAttach,0)
G(UnitCorner,3,0,3,1,"when attached, at the speed number's: 0 top left 1 top right 2 bottom left 3 bottom right")
G(UnitGapX,0,-300,300,1,"px right, from there")
G(UnitGapY,0,-300,300,1,"px down, from there")
G(SpeedX,0,-400,400,1,"px right")
G(SpeedY,0,-300,300,1,"px down")
G(RpmX,0,-400,400,1,"px right")
G(RpmY,0,-300,300,1,"px down")
G(InfoX,0,-400,400,1,"px right")
G(InfoY,0,-300,300,1,"px down")
G(RpmSize,11,8,22,1,"px")
G(ContextSize,9,7,20,1,"px")
G(Info,0,0,5,1,"0 none 1 street 2 county 3 make 4 make and model 5 model")
G(TextY,122,-200,400,1,"baseline y of the RPM number and the info line")
B(Shadow,1)
#undef group
#define group "Palette"
G(Theme,0,0,6,1,"Vice Motorsport Arctic Amber Emerald Monochrome Custom")
C(Start,0x69dce1)
C(Middle,0xcb9de4)
C(End,0xff69b4)
G(StopA,0,0,.49,.01,"custom fraction")
G(StopB,.65,.01,.99,.01,"custom fraction between A and C")
G(StopC,1,.51,1,.01,"custom fraction")
G(ColorMove,0,0,9,1,"0 off 1 neon 2 liquid 3 rainbow road 4 equalizer 5 aurora 6 inferno 7 police lights 8 lightning 9 nitro")
G(EqualizerBy,2,0,2,1,"0 revs 1 radio 2 radio, revs while it is off")
G(EqualizerForce,50,0,100,5,"how much the radio moves it / 50 normal")
G(ColorX,0,-400,400,1,"moves the animation right / negative left")
G(ColorY,0,-300,300,1,"moves the animation down / negative up")
G(ColorWild,1,0,2,.05,"how far it breaks out of the line, 0 stays inside")
G(ColorBright,1,.1,1,.05,"opacity of what is outside of the line")
G(ColorPace,1,0,3,.05,"times")
G(ColorBy,0,0,4,1,"faster with: 0 nothing 1 speed 2 revs 3 both 4 acceleration")
G(ColorSpan,.8,.2,3,.05,"how much of the line one run through the colors takes")
B(ColorBack,0)
C(SpeedColor,0xf4f4f5)
C(UnitColor,0xc5a2c9)
C(RpmColor,0xeeeeee)
C(InfoColor,0xdddddd)
C(ArrowColor,0xff69b4)
C(Warning,0xff6295)
C(GlowColor,0xff69b4)
C(Track,0x888888)
G(TrackAlpha,.22,0,1,.01,"unfilled opacity")
#undef group
#define group "Engine"
B(Bar,1)
G(BarX,0,-400,400,1,"px right")
G(BarY,0,-300,300,1,"px down")
G(LineShape,0,0,11,1,"0 soft bend 1 swoosh 2 wave 3 hills 4 engine wave 5 engine rumble / patterns: 6 ripple 7 zigzag 8 pulses 9 heartbeat 10 bursts 11 rough road")
G(Softness,6,1,20,.5,"how gently the line turns up, px")
G(BumpHeight,7,0,14,.5,"px, for every shape but soft bend and swoosh")
G(PatternLength,40,16,160,1,"px from one repeat to the next")
G(PatternSharp,.4,0,1,.05,"0 round to 1 pointed")
G(PatternLean,0,-1,1,.05,"steeper on one side")
G(PatternMix,0,0,1,.05,"how much of a second wave of the same kind")
G(PatternRatio,.6,.3,3,.05,"length of the second wave, times the first")
G(PatternEnds,.3,0,1,.05,"how much of the line the pattern takes to fade in and out")
G(PatternGrow,1,0,4,1,"height: 0 always full 1 with speed 2 with revs 3 both 4 with acceleration")
G(Streaks,0,0,1,.05,"brightness of the streaks of light along the line")
G(StreakGap,70,20,250,5,"px between two streaks")
G(StreakLength,.35,.05,1,.05,"of the gap")
G(FlowBy,1,0,4,1,"patterns and streaks move: 0 always the same 1 with speed 2 with revs 3 both 4 with acceleration")
B(FlowReverse,1)
G(FlowForce,12,3,40,1,"mph gained in a second where acceleration counts in full")
G(FlowPace,1,0,3,.05,"times")
G(FlowTop,120,20,250,5,"mph where speed counts in full")
B(FlowBack,0)
B(Numeric,1)
B(RpmRound,1)
G(Width,214,80,250,1,"flat px")
G(Incline,28.284,0,55,1,"diagonal length px")
G(Thickness,3.5,1,10,.5,"px")
B(Arrow,1)
G(Threshold,.95,.5,1,.01,"shift fraction")
G(ArrowSize,6,2,12,1,"px")
G(ArrowX,12,-400,400,1,"px beyond incline")
G(ArrowY,-5,-300,300,1,"px relative to bar")
G(Pulse,3,0,10,.25,"Hz / zero steady")
B(Estimate,0)
G(EstimateLimit,6500,1000,20000,100,"assumed RPM only when estimation enabled")
#undef group
#define group "Icons"
G(EngineIcon,1,0,2,1,"0 off / 1 when damaged / 2 always")
G(FuelIcon,2,0,2,1,"fuel, or battery in an electric car: 0 off / 1 below FuelBelow / 2 always")
G(FuelBelow,.25,.05,1,.05,"fraction")
G(FuelStyle,3,0,3,1,"0 icon 1 bar 2 triangle 3 dial")
G(FuelSpot,0,0,2,1,"0 with the engine icon 1 under the road name 2 past the end of the line")
G(FuelX,0,-400,400,1,"px right, for the fuel alone")
G(FuelY,0,-300,300,1,"px down, for the fuel alone")
G(FuelLength,60,20,250,1,"px")
G(FuelHeight,8,2,40,1,"px, twice this for the triangle's tall end")
C(FuelFill,0xf4f4f5)
C(FuelBack,0x888888)
G(FuelBackAlpha,.5,0,1,.05,"fraction")
B(FuelWarn,1)
B(FuelLabel,1)
B(DialLabel,0)
G(FuelLabelAt,0,0,3,1,"0 above 1 below 2 left 3 right of the gauge")
G(FuelLabelX,0,-200,200,1,"px right, from there")
G(FuelLabelY,0,-200,200,1,"px down, from there")
G(FuelLabelSize,11,6,40,1,"px")
B(IconLevels,1)
G(IconSpot,0,0,3,1,"0 upper right 1 along the upturn 2 left side 3 above the speed")
G(IconSize,18,10,40,1,"px")
G(IconX,0,-400,400,1,"px right, for the engine and fuel icons")
G(IconY,0,-300,300,1,"px down, for the engine and fuel icons")
B(BrakeIcon,1)
G(BrakeSpot,0,0,3,1,"0 between road name and RPM 1 with the other icons 2 end of the line 3 left of the speed")
G(BrakeSize,16,10,40,1,"px")
G(BrakeX,0,-400,400,1,"px right, for the handbrake icon")
G(BrakeY,0,-300,300,1,"px down, for the handbrake icon")
C(IconColor,0xf4f4f5)
C(IconWarn,0xffb32c)
C(IconAlert,0xff4d5e)
#undef group
#define group "Gear"
B(GearNumber,0)
G(GearSize,34,8,110,1,"px")
G(GearFont,0,0,10,1,"0 same as Font / otherwise as SpeedFont")
G(GearFrame,0,0,2,1,"0 none 1 circle 2 rounded box")
G(GearX,0,-700,700,1,"px right")
G(GearY,0,-400,400,1,"px down")
B(GearStick,0)
G(StickSpot,0,0,2,1,"0 left 1 right 2 above the speed number")
G(StickSize,56,20,240,2,"height px")
G(StickThick,3,1,14,.5,"groove px")
G(StickBall,6,2,24,.5,"radius of the knob px")
B(StickLabels,1)
B(StickLeft,0)
C(StickColor,0xf4f4f5)
G(StickAlpha,.6,.05,1,.05,"opacity of the grooves")
G(StickX,0,-700,700,1,"px right")
G(StickY,0,-400,400,1,"px down")
G(GearColorBy,0,0,2,1,"0 one color 1 by gear 2 as the RPM line at these revs")
C(GearColor,0xf4f4f5)
C(StickInk,0xff69b4)
C(GearR,0xff4d5e)
C(GearN,0x8fa3b8)
C(Gear1,0x69dce1)
C(Gear2,0x64e39d)
C(Gear3,0xe6ff69)
C(Gear4,0xffbb44)
C(Gear5,0xff8a3d)
C(Gear6,0xff69b4)
C(Gear7,0xcb9de4)
B(GearIdle,1)
B(GearSingle,0)
B(GearFlash,1)
B(GearWarn,1)
#undef group
#define group "Backing"
B(Backing,0)
G(BackingStyle,0,0,1,1,"0 soft shadow 1 solid")
G(BackingReach,36,1,60,1,"px it grows off each element / solid: 2 is a border, from 24 on it is one box")
B(BackingSpeed,1)
B(BackingUnit,1)
B(BackingBar,1)
B(BackingRpm,1)
B(BackingInfo,1)
B(BackingEngine,1)
B(BackingFuel,1)
B(BackingBrake,1)
B(BackingArrow,1)
B(BackingGear,1)
B(BackingStick,1)
C(BackingColor,0x000000)
G(BackingShade,.65,0,1,.05,"opacity")
#undef group
#define group "Motion"
G(StartUp,1,0,2,1,"0 off 1 when the engine starts 2 every time you get in")
G(StartTime,1.8,.6,2,.1,"seconds from ignition until all is back to normal")
G(StartTop,120,20,300,10,"mph or km/h the number sweeps up to")
G(StartFill,1,0,1,.05,"how far the RPM line fills")
B(ShiftSlam,1)
G(ShiftDepth,.45,.1,.9,.05,"how much of the line is lost at a gear change")
G(ShiftRise,.7,.2,2,.05,"seconds back up to the real revs")
B(Sparks,0)
G(SparkAmount,.5,.1,1,.05,"how many")
G(SparkFrom,.92,.6,.99,.01,"fraction of the redline")
C(SparkColor,0xffe2b0)
B(Erratic,1)
G(Onset,.8,.1,.99,.01,"fraction")
G(Jitter,3,0,10,.25,"edge px")
G(Frequency,16,0,35,1,"Hz")
G(Flicker,.18,0,1,.01,"edge alpha variation")
B(Glow,1)
G(Intensity,.24,0,1,.02,"glow alpha")
G(Smoothing,.045,0,.5,.005,"time constant seconds")
G(Retraction,55,5,150,5,"shift response per second")
B(WarningTint,1)
#undef group
#define group "Other"
B(AirAltitude,1)
G(AltUnits,0,0,1,1,"0 feet / 1 meters")
G(AltFrom,0,0,1,1,"0 above the sea / 1 above the ground")
G(AirUnits,0,0,3,1,"0 as Units / 1 MPH / 2 KM/H / 3 knots")
G(BoatUnits,3,0,3,1,"0 as Units / 1 MPH / 2 KM/H / 3 knots")
B(Trend,1)
B(TrendWarn,1)
G(TrendPull,25,5,100,1,"m/s down for PULL UP")
G(TrendStall,25,5,100,1,"m/s up for STALL")
G(TrendSize,30,10,120,1,"px")
G(TrendFont,0,0,10,1,"0 same as Font / otherwise as SpeedFont")
C(TrendDown,0xffbb44)
C(TrendUp,0x69dce1)
C(TrendPullColor,0xff3b3b)
C(TrendStallColor,0xffe033)
G(TrendX,0,-700,700,1,"px right")
G(TrendY,0,-400,400,1,"px down")
B(AirOwn,0)
B(BoatOwn,0)
};
// clang-format on
#undef group
constexpr int N = size(schema);
struct Config {
  double v[N]{};
  Config() {
    for (int i = 0; i < N; i++)
      v[i] = schema[i].initial;
  }
  constexpr static int index(const char *key) {
    for (int i = 0; i < N; i++)
      if (string_view(schema[i].name) == key)
        return i;
    return -1;
  }
};
#define V(k) cfg.v[integral_constant<int, Config::index(#k)>::value]
Config cfg; // the settings in use: those of the look worn, see wear()
// Aircraft and boats use the cars' settings until they are given their own. Then there are up
// to three sets: 0 cars and everything else, 1 aircraft, 2 boats.
enum Craft { Cars, Aircraft, Boats, Crafts };
constexpr const char *craftNames[] = {"Cars", "Aircraft", "Boats"};
int riding = Cars; // what is shown now
constexpr bool sharedSetting(int i) { // the same in all sets
  if (string_view(schema[i].group) == "Other")
    return true;
  for (const char *n : {"Units", "SpeedCurve", "MenuKey", "ReloadKey", "PreviewKey", "PadMenu", "Beneath", "HidePaused", "CheckForUpdates", "Language"})
    if (string_view(schema[i].name) == n)
      return true;
  return false;
}
struct Looks {
  Config set[Crafts];
  bool made[Crafts] = {true};
  int worn = Cars;
} looks;
bool ownLook(int craft) { return craft == Aircraft ? V(AirOwn) : craft == Boats ? V(BoatOwn) : true; }
void takeShared(Config &to, const Config &from) {
  for (int i = 0; i < N; i++)
    if (sharedSetting(i))
      to.v[i] = from.v[i];
}
void wear(int craft) {
  if (craft == looks.worn)
    return;
  looks.set[looks.worn] = cfg;
  if (!looks.made[craft])
    looks.set[craft] = looks.set[Cars], looks.made[craft] = true;
  takeShared(looks.set[craft], cfg);
  cfg = looks.set[craft], looks.worn = craft;
}
// What a setting goes back to: a look of its own goes back to that of the cars.
double usual(int i) { return looks.worn == Cars || sharedSetting(i) ? schema[i].initial : looks.set[Cars].v[i]; }
bool altitudeShown() { return riding == Aircraft && V(AirAltitude); } // in place of the revs and their line
int unitNow() { // 0 mph, 1 km/h, 2 knots
  const double own = riding == Aircraft ? V(AirUnits) : riding == Boats ? V(BoatUnits) : 0;
  return own ? int(own) - 1 : int(V(Units));
}
const char *unitName() {
  static const char *const names[] = {"MPH", "KM/H", "KNOTS"};
  return names[unitNow()];
}
fs::path file;
bool color(int i) { return schema[i].hi == 16777215; }
string value(int i, double x) {
  char b[40];
  if (color(i))
    sprintf_s(b, "#%06X", int(x));
  else if (string_view(schema[i].name) == "fSpeedMultiplier" && x == 1)
    return "1.0";
  else
    sprintf_s(b, "%.7g", x);
  return b;
}
string trim(string s) {
  auto a = s.find_first_not_of(" \t\r");
  return a == string::npos ? ""
                           : s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
}
struct Document {
  Config config;       // of the cars
  Config own[Crafts];  // aircraft and boats, where there are such settings
  bool has[Crafts]{};
  string extra;
  bool ok = true;
};
Document readIni() {
  Document doc;
  ifstream in(file);
  if (!in) {
    doc.ok = !fs::exists(file);
    return doc;
  }
  vector<array<double, 3>> later; // those of a look of its own: whose, which, what
  string s, section;
  while (getline(in, s)) {
    auto raw = s;
    s = trim(s.substr(0, s.find(';')));
    if (s.empty())
      continue;
    if (s.front() == '[') {
      section = s;
      continue;
    }
    auto pos = s.find('=');
    int i = Config::index(trim(s.substr(0, pos)).c_str()), whose = Cars;
    for (int c = Aircraft; c < Crafts && i >= 0; c++)
      if (section == "[" + string(craftNames[c]) + " " + schema[i].group + "]" && !sharedSetting(i))
        whose = c;
    if (i < 0 || pos == string::npos ||
        !whose && section != "[" + string(schema[i].group) + "]") {
      doc.extra += section + "\n" + raw + "\n";
      continue;
    }
    auto t = trim(s.substr(pos + 1));
    char *end = nullptr;
    if (t.empty() || (color(i) && (t.size() != 7 || t[0] != '#' ||
                                   t.find_first_not_of("0123456789abcdefABCDEF",
                                                       1) != string::npos)))
      continue;
    double x = color(i) ? double(strtoul(t.c_str() + 1, &end, 16))
                        : strtod(t.c_str(), &end);
    auto a = schema[i];
    if (!*end && isfinite(x)) {
      x = clamp(x, a.lo, a.hi);
      x = color(i) ? x
                   : clamp(a.initial + round((x - a.initial) / a.step) * a.step,
                           a.lo, a.hi);
      if (whose)
        later.push_back({double(whose), double(i), x});
      else
        doc.config.v[i] = x;
    }
  }
  for (auto &own : doc.own)
    own = doc.config; // what is not in the file is as for the cars
  for (auto &[whose, i, x] : later)
    doc.own[int(whose)].v[int(i)] = x, doc.has[int(whose)] = true;
  doc.ok = !in.bad();
  return doc;
}
bool save(const Document &all) {
  const Config &c = all.config;
  auto doc = readIni();
  if (!doc.ok)
    return false;
  auto temp = file;
  temp += L".new";
  ofstream out(temp);
  string last;
  for (int i = 0; i < N; i++) {
    auto a = schema[i];
    if (last != a.group) {
      last = a.group;
      out << "\n[" << last << "]\n";
    }
    if (string(a.name) == "HidePaused")
      out << "; No live data source on this build.\n";
    if (string(a.name) == "Bar")
      out << "; Uses live engine RPM. Each redline is learned as you drive.\n";
    out << "; " << a.help << " | default " << value(i, a.initial) << " | "
        << value(i, a.lo) << " .. " << value(i, a.hi) << " step " << a.step
        << "\n"
        << a.name << " = " << value(i, c.v[i]) << "\n";
  }
  for (int whose = Aircraft; whose < Crafts; whose++) {
    last.clear();
    for (int i = 0; i < N && all.has[whose]; i++) {
      if (sharedSetting(i))
        continue;
      if (last != schema[i].group) {
        out << "\n[" << craftNames[whose] << " " << schema[i].group << "]\n";
        if (last.empty())
          out << "; Used while " << (whose == Aircraft ? "AirOwn" : "BoatOwn") << " is 1. What is not here is as for the cars.\n";
        last = schema[i].group;
      }
      out << schema[i].name << " = " << value(i, all.own[whose].v[i]) << "\n";
    }
  }
  out << doc.extra;
  out.close();
  return out && MoveFileExW(temp.c_str(), file.c_str(),
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
bool save(const Config &cars) { // the others stay as they are in the file
  auto doc = readIni();
  if (!doc.ok)
    return false;
  doc.config = cars;
  return save(doc);
}
// All settings in use, to be saved; and the other way round.
Document gathered() {
  Document doc;
  for (int c = 0; c < Crafts; c++) {
    Config one = c == looks.worn ? cfg : looks.set[c];
    takeShared(one, cfg);
    (c ? doc.own[c] : doc.config) = one;
    doc.has[c] = c && looks.made[c];
  }
  return doc;
}
void apply(const Document &doc) {
  const int worn = looks.worn;
  for (int c = Aircraft; c < Crafts; c++)
    looks.set[c] = doc.own[c], looks.made[c] = doc.has[c];
  cfg = looks.set[Cars] = doc.config, looks.worn = Cars;
  if (ownLook(worn))
    wear(worn);
}
// The settings file for the running plugin file. With enable_plugin_watch, VISE runs a copy,
// plugins\.vise-hot\Gaugeworks.<number>.<process>.asi, whose name is new at every start:
// the settings still belong to plugins\Gaugeworks.asi.
fs::path settingsFile(const fs::path &plugin) {
  auto folder = plugin.parent_path();
  if (folder.filename() != L".vise-hot")
    return fs::path(plugin).replace_extension(L".ini");
  auto name = plugin.stem().stem().stem();
  name += L".ini";
  return folder.parent_path() / name;
}
// Versions before 1.2 left their settings beside that copy: takes over the newest ones when
// there are none in the right place yet.
void adoptSettings(const fs::path &plugin) {
  auto folder = plugin.parent_path();
  if (folder.filename() != L".vise-hot" || fs::exists(file))
    return;
  error_code e;
  fs::path best;
  fs::file_time_type when{};
  for (fs::directory_iterator it(folder, e), end; !e && it != end; it.increment(e)) {
    auto p = it->path();
    error_code bad;
    auto t = fs::last_write_time(p, bad);
    if (!bad && p.extension() == L".ini" && p.stem().stem().stem() == file.stem() && p.stem() != file.stem() &&
        (best.empty() || t > when))
      best = p, when = t;
  }
  if (!best.empty())
    fs::copy_file(best, file, e);
}
#include "game.hpp"
#include "gear.hpp"
struct Sample {
  uint64_t id = 0;
  double speed = NAN, rpm = NAN, limit = NAN, norm = NAN, shift = NAN;
  int gear = -1, top = -1;
  int slot = NoGear, slots = 0; // the gear to show and how many forward: see gear.hpp
  bool reverse = false, engine = true, ev = false, paused = false,
       scene = false,
       electric = false, // no engine to follow
       brake = false,    // the handbrake is on
       icons = false,    // show every icon, to look at them in the menu
       arrow = false;    // and the shift arrow
  double altitude = NAN, climb = NAN; // of an aircraft, in meters, and how fast that grows, in m/s
  bool plane = false; // not a helicopter
  int ride = 0, running = -1; // which time in a car; the engine: 1 on, 0 off, -1 not known
  double health = NAN, fuel = NAN; // 0 to 1; not known: no icon
  char label[128]{};
};
#include "engine.hpp"
mutex gate;
Sample live;
bool unquote(string_view in, string &out);
atomic<const char *> telemetry{"Waiting for Gaugeworks.luau"};
vise_host_api_v1 api{};
chrono::steady_clock::time_point sampled, revved;
double revs = NAN, redline = NAN;
int rides = 0;    // goes up every time the player gets behind a wheel
chrono::steady_clock::time_point boarded; // when that was
bool away = true; // out of the car, not just a cutscene in between
void receive(void *, vise_str_view_t, vise_str_view_t payload) {
  if (!payload.data || !payload.len || payload.len > 48)
    return;
  double speed = 0;
  auto end = payload.data + payload.len;
  auto result = from_chars(payload.data, end, speed);
  if (result.ec != errc{} || result.ptr != end || !isfinite(speed))
    return;
  lock_guard<mutex> lock(gate);
  sampled = chrono::steady_clock::now();
  live = {};
  if (speed >= 0) {
    live.speed = speed;
    live.id = 1;
    if (away)
      rides++, boarded = sampled, away = false;
    live.ride = rides;
  } else if (speed == -1 || speed == -3)
    away = true;
  telemetry.store(speed >= 0    ? "Vehicle speed connected"
                  : speed == -3 ? "Not driving" : speed == -4 ? "Cutscene / scripted camera" : speed == -1 ? "No vehicle detected"
                                : "Speed unavailable");
}
// Engine rpm times 100000 plus the car's redline. Negative: nothing to show.
void receiveRevs(void *, vise_str_view_t, vise_str_view_t payload) {
  double n = 0;
  if (!payload.data || !payload.len || payload.len > 48)
    return;
  auto end = payload.data + payload.len;
  auto r = from_chars(payload.data, end, n);
  if (r.ec != errc{} || r.ptr != end || !isfinite(n))
    return;
  double rpm = floor(n / 1e5), limit = n - rpm * 1e5;
  bool good = n >= 0 && rpm <= 20000 && limit >= 1000 && limit <= 20000;
  lock_guard<mutex> lock(gate);
  revved = chrono::steady_clock::now();
  revs = good ? rpm : NAN;
  redline = good ? limit : NAN;
}
// 1 for an electric car.
atomic<bool> electricCar{false};
void receiveElectric(void *, vise_str_view_t, vise_str_view_t payload) {
  electricCar = payload.data && payload.len && payload.data[0] == '1';
}
// "kind sea ground climb plane": 0 car, 1 aircraft, 2 boat; meters above the sea and above
// the ground; m/s upwards; 1 for a plane, 0 for a helicopter.
struct {
  int kind = Cars;
  double sea = NAN, ground = NAN, climb = NAN;
  bool plane = false;
} craftNow;
chrono::steady_clock::time_point craftAt;
void receiveCraft(void *, vise_str_view_t, vise_str_view_t payload) {
  if (!payload.data || !payload.len || payload.len > 96)
    return;
  string text(payload.data, payload.len), words;
  if (!unquote(text, words))
    words = text;
  int kind = 0;
  double sea = NAN, ground = NAN, climb = NAN;
  int plane = 0;
  if (sscanf_s(words.c_str(), "%d %lf %lf %lf %d", &kind, &sea, &ground, &climb, &plane) < 1 || kind < 0 || kind >= Crafts)
    return;
  auto good = [](double v) { return isfinite(v) && abs(v) < 1e5 ? v : NAN; };
  lock_guard<mutex> lock(gate);
  craftAt = chrono::steady_clock::now();
  craftNow = {kind, good(sea), good(ground), abs(climb) < 1000 ? climb : NAN, plane == 1};
}
// "engine fuel handbrake running": the first two from 0 to 1, or -1 when the game does not say.
struct Status {
  double health = NAN, fuel = NAN;
  bool brake = false;
  int running = -1;
} statusNow;
chrono::steady_clock::time_point statusAt;
void receiveStatus(void *, vise_str_view_t, vise_str_view_t payload) {
  if (!payload.data || !payload.len || payload.len > 64)
    return;
  string text(payload.data, payload.len), words;
  if (!unquote(text, words))
    words = text;
  double health = 0, fuel = 0;
  int brake = 0, running = -1;
  if (sscanf_s(words.c_str(), "%lf %lf %d %d", &health, &fuel, &brake, &running) < 3)
    return;
  auto part = [](double v) { return v >= 0 && v <= 1.001 ? min(v, 1.) : NAN; };
  lock_guard<mutex> lock(gate);
  statusAt = chrono::steady_clock::now();
  statusNow = {part(health), part(fuel), brake == 1, running == 0 || running == 1 ? running : -1};
}
// Names for the info line: street, county, make, full name, model, one per line in
// a JSON string.
chrono::steady_clock::time_point named;
string names[5];
bool unquote(string_view in, string &out) {
  if (in.size() < 2 || in.front() != '"' || in.back() != '"')
    return false;
  in = in.substr(1, in.size() - 2);
  unsigned high = 0;
  for (size_t i = 0; i < in.size(); ++i) {
    if (in[i] != '\\') {
      out += in[i];
      continue;
    }
    if (++i >= in.size())
      return false;
    char c = in[i];
    if (c == 'n')
      out += '\n';
    else if (c == '"' || c == '\\' || c == '/')
      out += c;
    else if (c == 'u') {
      unsigned v = 0;
      if (i + 4 >= in.size() ||
          from_chars(in.data() + i + 1, in.data() + i + 5, v, 16).ptr != in.data() + i + 5)
        return false;
      i += 4;
      if (v >= 0xD800 && v < 0xDC00) {
        high = v;
        continue;
      }
      if (v >= 0xDC00 && v < 0xE000) {
        if (!high)
          return false;
        v = 0x10000 + ((high - 0xD800) << 10) + (v - 0xDC00);
      }
      high = 0;
      if (v < 0x80)
        out += char(v);
      else if (v < 0x800)
        out += {char(0xC0 | v >> 6), char(0x80 | v & 63)};
      else if (v < 0x10000)
        out += {char(0xE0 | v >> 12), char(0x80 | v >> 6 & 63), char(0x80 | v & 63)};
      else
        out += {char(0xF0 | v >> 18), char(0x80 | v >> 12 & 63), char(0x80 | v >> 6 & 63), char(0x80 | v & 63)};
    } else
      out += ' ';
  }
  return true;
}
void receiveNames(void *, vise_str_view_t, vise_str_view_t payload) {
  string all;
  if (!payload.data || payload.len > 8192 ||
      !unquote({payload.data, size_t(payload.len)}, all))
    return;
  string next[5];
  size_t at = 0;
  for (int i = 0; i < 5; ++i) {
    size_t end = all.find('\n', at);
    if ((end == string::npos) != (i == 4))
      return;
    next[i] = all.substr(at, end - at);
    at = end + 1;
  }
  lock_guard<mutex> lock(gate);
  named = chrono::steady_clock::now();
  for (int i = 0; i < 5; ++i)
    names[i].swap(next[i]);
}
uint64_t gameBase = 0, gameSize = 0;
const char *hiddenBy = ""; // what kept the speedometer away just before the menu opened
constexpr double cruise = 65.; // mph
// Which car this is, from the script: its game top speed in tenths of a mph times
// 10000, plus its real-life top speed in mph. 0 when the car is not in the table.
atomic<int> carSpec{0};
void receiveCar(void *, vise_str_view_t, vise_str_view_t payload) {
  double n = 0;
  if (!payload.data || !payload.len || payload.len > 48)
    return;
  auto end = payload.data + payload.len;
  auto r = from_chars(payload.data, end, n);
  if (r.ec != errc{} || r.ptr != end || !(n >= 0 && n < 1e8))
    return;
  int spec = int(n), game = spec / 10000, real = spec % 10000;
  carSpec = game >= 800 && game <= 5000 && real >= 80 && real <= 500 ? spec : 0;
}
// Game mph above cruise to real-life mph. Nothing is capped: past a car's stock
// top speed the reading rises 1:1, so a tuned car shows a little more.
double realistic(double mph, int spec) {
  if (spec) {
    const double game = spec / 10000 / 10., real = spec % 10000;
    const double t = min(1., (mph - cruise) / (game - cruise));
    return mph + (real - game) * t * t * (3. - 2. * t);
  }
  // Unlisted vehicles: fitted to 36 cars. Vans stay near true, sports cars gain
  // about 45 and supercars about 55.
  auto s = [](double v) { return 57. / (1. + exp((112. - v) / 13.)); };
  return mph + s(mph) - s(cruise);
}
int speed(double m) {
  if (!isfinite(m) || abs(m) < V(Deadzone)) return 0;
  const double mph = abs(m) * 2.236936;
  double factor = V(fSpeedMultiplier);
  if (riding != Cars)
    ; // the curves are of cars: here it is the true speed
  else if (V(SpeedCurve) && mph > 0. && mph <= 60.) {
    // Smoothstep on either side of the 2 mph peak correction.
    const double t = mph <= 27. ? mph / 27. : (60. - mph) / 33.;
    factor *= 1. - 2. * t * t * (3. - 2. * t) / mph;
  } else if (V(SpeedCurve) == 2 && mph > cruise) {
    // Mode 1 leaves the high end alone: the number is the game's own speed.
    factor *= realistic(mph, carSpec.load()) / mph;
  }
  static const double units[] = {2.236936, 3.6, 1.943844};
  return int(round(min(9999., abs(m) * units[unitNow()] * factor)));
}
double sat(double x) { return clamp(x, 0., 1.); }
// Where the phone or a call is on the screen, as fractions of it: "x y w h", or "0".
// A fifth number, 1, says a message is up somewhere.
struct Cover {
  double x = 0, y = 0, w = 0, h = 0;
  int message = 0;
};
Cover coverNow;
chrono::steady_clock::time_point covered_at;
void receiveCover(void *, vise_str_view_t, vise_str_view_t payload) {
  if (!payload.data || !payload.len || payload.len > 96)
    return;
  string text(payload.data, payload.len), words;
  if (!unquote(text, words))
    words = text;
  Cover c;
  if (sscanf_s(words.c_str(), "%lf %lf %lf %lf %d", &c.x, &c.y, &c.w, &c.h, &c.message) < 4 ||
      !isfinite(c.x + c.y + c.w + c.h) || c.w < 0 || c.h < 0)
    c = {};
  lock_guard<mutex> lock(gate);
  covered_at = chrono::steady_clock::now();
  coverNow = c;
}
// How much of the speedometer shows: out within a tenth of a second, back a little
// slower once the way has been clear for a moment.
struct Room {
  double shown = 1, clear = 1;
  double update(bool covered, double dt) {
    clear = covered ? 0 : clear + dt;
    if (covered)
      shown = max(0., shown - dt / .1);
    else if (clear > .25)
      shown = min(1., shown + dt / .2);
    return shown;
  }
} room;
#include "shift.hpp"
#include "climb.hpp"
struct Motion {
  uint64_t id = 0;
  int gear = -1;
  double step = 0; // seconds this frame took
  double bar = 0, time = 0, still = 0, heat = 0, travel = 0, roll = 0;
  Gears gears;
  Shifter shifter;
  Climb climbing;
  Slam slam;
  Sparks sparks;
  double calm = NAN, push = 0, way = 0; // speed a moment ago; acceleration, 1 in full; how the flow goes by it
  bool pushing = false;
  double flow = 0, glide = 0, quick = 0; // how far the pattern and the streaks have moved, px; speed, 0 to 1
  double kick = 0; // 1 at a gear change, gone soon after
  double tint = 0, tilt = 0, sway = 0; // how far moving colors have come; a liquid pushed aside, and how fast it swings
  double radio = 0; // how far the equalizer has gone over from the revs to the radio
  double climb = 0, last = NAN, beat = 0, work = 0; // for Engine rumble: revs rising or falling, and how hard it works
  bool warn = false, hot = false, edge = false, rolling = false;
  int shown = 0;
  // What moves or raises a pattern: 0 always the same, 1 speed, 2 revs, 3 both. An electric
  // car has no revs to follow, its speed counts instead.
  double drive(int by, bool electric, double same) const {
    const double turning = electric ? quick : bar;
    return by == 4 ? sat(push) : by == 0 ? same : by == 1 ? quick : by == 2 ? turning : (quick + turning) / 2;
  }
  double update(Sample s, double dt) {
    bool fresh = id != s.id;
    if (fresh) {
      *this = {};
      id = s.id;
    }
    time += dt, step = dt;
    // From rest, wait for 2 mph (3 km/h, the same pace) before leaving 0, so idle
    // jitter stays hidden. Slowing down still counts through 1.
    shown = speed(s.speed);
    rolling = shown && (rolling || !V(SteadyZero) || shown >= (unitNow() == 1 ? 3 : 2));
    if (!rolling)
      shown = 0;
    still = shown ? 0 : still + dt;
    accelerate(s.speed, dt);
    climbing.update(riding == Aircraft && V(Trend) ? s.climb : NAN, s.plane, dt, V(TrendPull), V(TrendStall), V(TrendWarn));
    shifter.update(s.slot, s.slots, dt, abs(s.speed) < .3 && (s.running == 0 || !(s.norm > .35)), V(GearIdle), V(GearSingle));
    double r = isfinite(s.norm) ? s.norm : s.limit > 0 ? s.rpm / s.limit : NAN;
    if (!s.engine || s.ev || !isfinite(r) || r < 0 || r > 1.2) {
      warn = edge = hot = false;
      bar = heat = 0;
      gear = -1;
      slam = {}, gears = {}, sparks.list.clear();
      return -1;
    }
    r = sat(r);
    // No gear is reported while driving, so a sudden fall in revs counts as one.
    bool change = gear >= 0 && s.gear != gear || s.gear < 0 && r < bar - .12;
    const bool shifted = s.gear < 0 ? gears.changed(time, dt, r, s.speed) : gear >= 0 && s.gear != gear;
    kick = shifted && !fresh ? 1 : kick * exp(-dt / .18);
    if (shifted && !fresh && V(ShiftSlam))
      slam.hit();
    const double lost = V(ShiftDepth) * slam.update(dt, V(ShiftRise));
    gear = s.gear;
    double threshold = s.shift > 0 && s.shift <= 1 ? s.shift : V(Threshold);
    warn = !change && !s.reverse && s.speed > .5 && gear != 0 &&
           (s.top <= 0 || gear < s.top) && r >= threshold - (warn ? .015 : 0);
    edge = r >= V(Onset) - (edge ? .01 : 0);
    hot = r >= .90 - (hot ? .01 : 0);
    heat = hot && !change ? sat((r - .89) / .11) : 0;
    double rate = change         ? V(Retraction)
                  : V(Smoothing) ? 1 / V(Smoothing)
                                 : 1e6;
    bar = fresh || change && r >= bar ? r
                                      : bar + (r - bar) * (1 - exp(-dt * rate));
    travel = fmod(travel + dt * (2 + 16 * bar), 6.283185307);
    roll = fmod(roll + dt * (.08 + .5 * bar), 1.);
    quick = sat(s.speed * 2.2369363 / V(FlowTop));
    // Never more than 8 repeats a second, or the eye sees it going backwards.
    const double pace = (V(FlowBack) ? -240 : 240) * V(FlowPace) * (V(FlowBy) == 4 ? way : drive(int(V(FlowBy)), s.electric, .5)) * dt;
    auto most = [&](double length) { return clamp(pace, -8 * length * dt, 8 * length * dt); };
    flow += most(V(PatternLength) * (V(PatternMix) ? min(1., V(PatternRatio)) : 1)), glide += most(V(StreakGap));
    // Moving colors never stand quite still, unless their pace is 0.
    tint += dt * V(ColorPace) * (.15 + .85 * drive(int(V(ColorBy)), s.electric, 1));
    const double swing = min(dt, .05); // it runs back when you accelerate, and swings a while
    sway += swing * (30 * (push - tilt) - 3 * sway), tilt = clamp(tilt + swing * sway, -2., 2.);
    if (dt > 0) { // full revs in two seconds is hard work, letting go calms it
      const double now = isfinite(last) ? clamp((r - last) / dt, -3., 3.) : 0;
      climb += (now - climb) * (1 - exp(-dt / .09));
      last = r;
      // Hard work is also gaining speed in a high gear, where the revs climb slowly.
      const double pull = max(clamp(climb / .5, 0., 1.), .8 * max(0., push)), ease = max(clamp(-climb / .6, 0., 1.), .6 * max(0., -push));
      const double hard = clamp(.26 + .7 * r + .45 * pull - .25 * ease, .15, 1.) * sat(r / .04);
      work += (hard - work) * (1 - exp(-dt / (hard > work ? .05 : .16)));
    }
    beat = fmod(beat + dt * (1.2 + 3.6 * bar + 1.5 * sat(climb)), 1.);
    double phase = time * V(Frequency) * 6.283185;
    double jitter = edge && !change && V(Erratic)
                        ? V(Jitter) *
                              pow(sat((r - V(Onset)) / (1 - V(Onset))), 1.4) *
                              (.6 * sin(phase) + .4 * sin(phase * 1.71))
                        : 0;
    const double tip = sat(bar * (1 - lost) + jitter / (V(Width) + V(Incline)));
    const double extreme = V(Sparks) && !change && lost < .05 && r >= V(SparkFrom) ? .4 + .6 * sat((r - V(SparkFrom)) / (1 - V(SparkFrom))) : 0;
    sparks.update(dt, extreme * V(SparkAmount), tip);
    return tip;
  }
  // Which way pattern and streaks go right now: to the left?
  bool leftward() const { return (V(FlowBack) != 0) != (V(FlowBy) == 4 && way < 0); }
  void accelerate(double v, double dt) {
    constexpr double Over = .15; // seconds it is measured over
    if (!isfinite(calm))
      calm = v;
    if (dt <= 0)
      return;
    calm += (v - calm) * (1 - exp(-dt / Over));
    push = clamp((v - calm) / Over * 2.2369363 / V(FlowForce), -1., 1.);
    pushing = push > (pushing ? .02 : .05);
    // Not accelerating: slowly the other way, faster when braking, and still when standing.
    const double want = v < .3 && !pushing ? 0 : pushing ? .12 + .88 * push : V(FlowReverse) ? -.12 - .88 * max(0., -push) : .12;
    way += (want - way) * (1 - exp(-dt / .12));
  }
} motion;
#include "ignition.hpp"
struct Tint {
  float r, g, b;
  Tint(int c)
      : r((c >> 16) / 255.f), g((c >> 8 & 255) / 255.f), b((c & 255) / 255.f) {}
};
Tint mix(Tint a, Tint b, double f) {
  float t = float(sat(f));
  a.r += (b.r - a.r) * t;
  a.g += (b.g - a.g) * t;
  a.b += (b.b - a.b) * t;
  return a;
}
// The colors along the line, looked up once for all of its columns.
struct Gradient {
  Tint start, middle, end;
  double a, b, c;
  Tint operator()(double u) const { return u < b ? mix(start, middle, (u - a) / (b - a)) : mix(middle, end, (u - b) / (c - b)); }
};
Gradient colors() {
  static constexpr int pal[][3] = {
      {0x69dce1, 0xcb9de4, 0xff69b4}, {0xeeeeee, 0xeeeeee, 0xff3030},
      {0xedfaff, 0x80cfff, 0x237bff}, {0xfff2c7, 0xffbb44, 0xff641f},
      {0xe0ffda, 0x64e39d, 0xe6ff69}, {0x999999, 0xdddddd, 0xffffff}};
  int p = int(V(Theme));
  bool custom = p == 6;
  double a = custom ? V(StopA) : 0, c = custom ? V(StopC) : 1,
         b = custom   ? clamp(V(StopB), a + .001, c - .001)
             : p == 1 ? .9
                      : .65;
  Tint middle(custom ? int(V(Middle)) : pal[p][1]);
  return {custom ? int(V(Start)) : pal[p][0], middle, custom ? int(V(End)) : pal[p][2], a, b, c};
}
Tint gradient(double u) { return colors()(u); }
#include "colors.hpp"
vise_str_view_t view(const char *s) { return {s, strlen(s)}; }
#include "backing.hpp"
#include "label.hpp"
#include "pieces.hpp"
#include "fonts.hpp"
#include "language.hpp"
#include "sheet.hpp"
#include "curve.hpp"
#include "radio.hpp"
#include "show.hpp"
#include "icons.hpp"
struct Canvas {
  const vise_draw_api_v1 *d;
  double x, y, z, alpha;
  Sheet *under = nullptr; // set: drawn by the game, beneath its interface
  Type *type = &::type;
  void line(double a, double b, double c, double e, Tint k, double w,
            double opacity = 1) {
    d->draw_line(d->ctx, x + a * z, y + b * z, x + c * z, y + e * z, k.r, k.g,
                 k.b, alpha * opacity, w * z);
  }
  bool modern() {
    return d->size >=
               offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void *) &&
           d->draw_text_px && d->measure_text_px;
  }
  // Capitals as tall as the host's own text has them (it may size by em or by line),
  // the baseline .19 of the size above its foot.
  static constexpr double Foot = .19;
  double cap() {
    static const double c = .526 / 64 * Label::fit("H", plainWidth("H", 64) * z, 64 * z) / z;
    return c;
  }
  int current = 0; // the font of the text being drawn, set by use()
  void use(double own) { current = own ? int(own) - 1 : int(V(Font)); }
  int font() { return current; }
  // Text the host cannot draw goes the way of the other fonts, in the original look.
  bool own(const char *s) { return font() || Han::in(s); }
  static vector<string> letters(const string &s) {
    vector<string> out;
    for (char c : s)
      if ((c & 192) == 128 && !out.empty())
        out.back() += c;
      else
        out.push_back(string(1, c));
    return out;
  }
  double width(const char *s, double h) {
    if (own(s)) {
      wstring w = widen(s);
      int face = faceFor(font(), w);
      return type->width(face, w, h * cap());
    }
    return plainWidth(s, h);
  }
  double plainWidth(const char *s, double h) {
    float w = 0, t = 0;
    if (modern())
      d->measure_text_px(d->ctx, view(s), z * h, 0, &w, &t);
    else
      d->measure_text(d->ctx, view(s), z * h / 16, &w, &t);
    return w / z;
  }
  void text(double a, double b, const char *s, double h, Tint k,
            int align = 0) {
    if (under) { // letter by letter, so new words need no new pictures
      wstring w = widen(s);
      const int face = faceFor(font(), w);
      const double tall = h * cap();
      double pen = a - (align == 2 ? type->width(face, w, tall) : 0);
      const size_t start = under->startText();
      for (wchar_t c : w) {
        under->layer = 0;
        if (!type->draw(d, face, wstring(1, c), tall * z, 0, faces[face].lean, x + pen * z, y + (b - h * Foot) * z, k,
                        int(V(GlowColor)), alpha, V(Shadow), z))
          under->full = true;
        pen += type->step(face, c) * tall;
      }
      under->endText(start);
      return;
    }
    if (own(s)) {
      wstring w = widen(s);
      int face = faceFor(font(), w);
      double left = a - (align == 2 ? type->width(face, w, h * cap()) : 0);
      if (type->draw(d, face, w, h * cap() * z, 0, faces[face].lean, x + left * z, y + (b - h * Foot) * z, k,
                    int(V(GlowColor)), alpha, V(Shadow), z))
        return;
    }
    if (backing.on) {
      const wstring w = widen(s);
      vector<double> at;
      double pen = 0;
      for (size_t i = 0, n = 0; s[i]; i += n) {
        for (n = 1; (s[i + n] & 192) == 128; n++)
          ;
        at.push_back(pen * z), pen += plainWidth(string(s + i, n).c_str(), h);
      }
      const double cell = h * cap() / (.526 / 64) / 64 * z;
      if (at.size() == w.size())
        outlines.leave(w, at, h * z, cell, x + (a - (align == 2 ? pen : 0)) * z, y + (b - h) * z);
    }
    if (!modern()) {
      d->draw_text(d->ctx, x + a * z, y + (b - h) * z, view(s), h * z / 16, k.r,
                   k.g, k.b, alpha, align);
      return;
    }
    if (V(Shadow))
      d->draw_text_px(d->ctx, x + a * z + 1, y + (b - h) * z + 1, view(s),
                      h * z, 0, 0, 0, 0, alpha * .45, align);
    d->draw_text_px(d->ctx, x + a * z, y + (b - h) * z, view(s), h * z, 0, k.r,
                    k.g, k.b, alpha, align);
  }
  // A number whose digits all take the same room. a: its right edge. False: not drawn.
  bool number(string s, double a, double b, double cap, double gap, double lean, Tint k) {
    const int face = font();
    double slot = 0, pen = a;
    for (wchar_t c = '0'; c <= '9'; c++)
      slot = max(slot, type->step(face, c) * cap);
    bool ok = true;
    const size_t start = under ? under->startText() : 0;
    for (size_t i = s.size(); i-- && ok;) {
      if (under)
        under->layer = 0;
      wstring w(1, wchar_t(s[i]));
      double own = type->step(face, w[0]) * cap;
      pen -= slot + gap;
      ok = type->draw(d, face, w, cap * z, 0, lean, x + (pen + gap + (slot - own) / 2) * z, y + b * z, k,
                     int(V(GlowColor)), alpha, V(Shadow), z);
    }
    if (under)
      under->endText(start);
    else
      type->ahead(d, face, cap * z, lean);
    return ok;
  }
  // What the last number took up: left and right at its foot, where its top and foot are, and
  // how far it leans over between them.
  struct Taken {
    double left = 0, right = 0, top = 0, foot = 0, lean = 0;
  } taken;
  void digits(int n, double unitLeft) {
    if (int face = font()) {
      string s = n == Dashes ? "--" : to_string(n);
      double cap = 64 * V(SpeedSize) / 80, slot = 0;
      for (wchar_t c = '0'; c <= '9'; c++)
        slot = max(slot, type->step(face, c));
      const double places = max<size_t>(3, s.size()), room = unitLeft - 8 - 25;
      cap *= min(1., (room - places * V(Tracking)) / (places * slot * cap));
      const double end = 25 + places * (slot * cap + V(Tracking)) - V(Tracking), lean = max(faces[face].lean, V(Italic) * .16);
      taken = {end - s.size() * (slot * cap + V(Tracking)) + V(Tracking), end, 84.5 - cap, 84.5, lean * cap};
      if (number(s, end, 84.5, cap, V(Tracking), lean, V(SpeedColor)))
        return;
    }
    static const int masks[] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111, 64}; // 10: a dash
    const string all = n == Dashes ? "--" : to_string(n);
    size_t left_ = all.size();
    auto glyph = [&] { return all[left_ - 1] == '-' ? 10 : all[left_ - 1] - '0'; }; // from the right
    static const int seg[][4] = {
        {2, 0, 38, 0},  {40, 2, 40, 29}, {40, 33, 40, 60}, {2, 62, 38, 62},
        {0, 33, 0, 60}, {0, 2, 0, 29},   {2, 31, 38, 31}};
    double scale = min(V(SpeedSize) / 80., (unitLeft - 34 - 3 * V(Tracking)) /
                                               (n >= 1000 ? 207. : 154.));
    double x0 = 25 + (n >= 1000 ? 3 : 2) * (51 * scale + V(Tracking));
    taken = {x0 - (all.size() - 1) * (51 * scale + V(Tracking)), x0 + 40 * scale, 83 - 62 * scale, 83, V(Italic) * .16 * 62 * scale};
    if (under) { // each digit once, then placed
      const size_t start = under->startText();
      do {
        const double edge = ceil((V(Stroke) + 2) * z) + 2;
        vector<Sheet::Stroke> strokes;
        for (int j = 0; j < 7; j++)
          if (masks[glyph()] & (1 << j)) {
            auto p = seg[j];
            auto sx = [&](int i) { return edge + z * scale * (p[i] + V(Italic) * .16 * (62 - p[i + 1])); };
            strokes.push_back({sx(0), edge + p[1] * scale * z, sx(2), edge + p[3] * scale * z});
          }
        const int w = int(ceil((40 + abs(V(Italic)) * 10) * scale * z + 2 * edge)), h = int(ceil(62 * scale * z + 2 * edge));
        auto stamp = [&](double width) {
          char key[80];
          sprintf_s(key, "digit %d %.3f %.3f %.3f", glyph(), scale * z, width * z, V(Italic));
          return under->stamp(key, w, h, [&](int i, int j) { return Sheet::covered(strokes, width * z, i + .5, j + .5); });
        };
        const double left = round(x + x0 * z) - edge, top = round(y + (83 - 62 * scale) * z) - edge, o = max(1., round(z));
        under->layer = 0;
        if (V(Shadow))
          under->put(stamp(V(Stroke) + 1), left + o, top + o, w, h, 0, alpha * .38);
        under->layer = 1;
        if (!under->put(stamp(V(Stroke)), left, top, w, h, V(SpeedColor), alpha))
          under->full = true;
        x0 -= 51 * scale + V(Tracking);
      } while (--left_);
      under->endText(start);
      return;
    }
    do {
      for (int j = 0; j < 7; j++)
        if (masks[glyph()] & (1 << j)) {
          auto p = seg[j];
          auto sx = [&](int i) {
            return x0 + scale * (p[i] + V(Italic) * .16 * (62 - p[i + 1]));
          };
          double y1 = 83 + (p[1] - 62) * scale, y2 = 83 + (p[3] - 62) * scale;
          if (V(Shadow))
            line(sx(0) + 1, y1 + 1, sx(2) + 1, y2 + 1, 0, V(Stroke) + 1, .38);
          line(sx(0), y1, sx(2), y2, V(SpeedColor), V(Stroke));
          backing.stick(x + sx(0) * z, y + y1 * z, x + sx(2) * z, y + y2 * z, V(Stroke) * z);
        }
      x0 -= 51 * scale + V(Tracking);
    } while (--left_);
  }
  struct Place {
    double x, y;
  };
  // The word at the fuel gauge: on for the bar and the triangle, which do not say what they
  // are, and off for the icon and the dial, unless chosen otherwise.
  static bool named() { return V(FuelStyle) == FuelBar || V(FuelStyle) == FuelTriangle ? V(FuelLabel) : V(DialLabel); }
  // Its width, about, by its size.
  static double wordWide(bool electric) { return .5 * letters(W(electric ? "Battery" : "Fuel")).size(); }
  // Room it needs over (0) or under (1) the gauge, where other things may be.
  static double wordRoom(int side) { return named() && V(FuelLabelAt) == side ? V(FuelLabelSize) + 2 : 0; }
  // Where it starts, on its baseline. p: the middle of the gauge.
  static Place wordAt(Place p, double wide) {
    const Place size = iconSize(1);
    const double tall = V(FuelLabelSize);
    const bool flat = V(FuelStyle) == FuelBar || V(FuelStyle) == FuelTriangle;
    const int at = int(V(FuelLabelAt));
    Place t{p.x - (flat ? max(size.x, wide) : wide) / 2, p.y + tall * .36}; // over the start of a bar, over the middle of others
    if (at == 0)
      t.y = p.y - size.y / 2 - 4;
    else if (at == 1)
      t.y = p.y + size.y / 2 + tall * .8 + 3;
    else
      t.x = at == 2 ? p.x - size.x / 2 - 5 - wide : p.x + size.x / 2 + 5;
    return {t.x + V(FuelLabelX), t.y + V(FuelLabelY)};
  }
  // How big: 0 engine, 1 fuel, 2 handbrake.
  static Place iconSize(int n) {
    if (n == 1 && V(FuelStyle))
      return {V(FuelLength), Gauge::tall(int(V(FuelStyle)), V(FuelLength), V(FuelHeight))};
    const double tall = n == 2 ? V(BrakeSize) : V(IconSize);
    return {tall * Icon::Wide / Icon::Tall, tall};
  }
  // The middle of one. labelRight: where MPH ends; rpmLeft: where the RPM number starts.
  static Place iconAt(int n, double labelRight, double rpmLeft, double unitY = V(UnitY)) {
    const Place me = iconSize(n);
    const double rise = V(Incline) * .70710678;
    const int own = int(V(BrakeSpot)), apart = int(V(FuelSpot));
    const int spot = n == 1 && apart ? 4 + apart : n < 2 || own == 1 ? int(V(IconSpot)) : own == 0 ? 4 : own == 2 ? 1 : 2;
    // Room taken by those before this one, in a row or column.
    auto taken = [&](initializer_list<int> before, bool down) {
      double sum = 0;
      for (int i : before)
        if (i == 0 ? V(EngineIcon) != 0 : i == 1 && V(FuelIcon) && !apart)
          sum += down ? iconSize(i).y + 8 + (i == 1 ? wordRoom(0) + wordRoom(1) : 0) : iconSize(i).x + 4;
      return sum;
    };
    const double above = n == 1 ? wordRoom(0) : 0, below = n == 1 ? wordRoom(1) : 0;
    Place p{};
    if (spot == 0) { // above MPH, fuel at the right
      const double used = n == 1 ? 0 : n == 0 ? taken({1}, false) : taken({1, 0}, false);
      p = {labelRight - used - me.x / 2, unitY - V(UnitSize) * .9 - 6 - me.y / 2 - below};
    } else if (spot == 1) { // stepping up beside the upturn, clear of the shift arrow
      const double x = 30 + V(Width) + rise + V(BarX), y = 103 - rise + V(BarY);
      p = n == 0 ? Place{x + 10, y + 34} : n == 1 ? Place{x + 34 + (V(FuelStyle) ? me.x / 2 - 12 : 0), y + 8} : Place{x + 36, y + 34};
    } else if (spot == 2) { // a column
      const double used = n == 0 ? 0 : n == 1 ? taken({0}, true) : taken({0, 1}, true);
      p = {23 - me.x / 2 + V(SpeedX), 32 - V(IconSize) / 2 + used + me.y / 2 + above + V(SpeedY)};
    } else if (spot == 3) { // a row over the digits
      const double used = n == 0 ? 0 : n == 1 ? taken({0}, false) : taken({0, 1}, false);
      p = {35 + used + me.x / 2 + V(SpeedX), 81 - 64 * V(SpeedSize) / 80 - me.y / 2 - below + V(SpeedY)};
    } else if (spot == 4) // the handbrake, beside the RPM number
      p = {rpmLeft - 7 - me.x / 2, V(TextY) + V(RpmY) - V(RpmSize) * .55};
    else if (spot == 5) // the fuel, under the road name
      p = {30 + me.x / 2 + V(InfoX), V(TextY) + V(InfoY) + 8 + me.y / 2 + above};
    else // the fuel, past the end of the line
      p = {30 + V(Width) + rise + 26 + me.x / 2 + V(BarX), max(103 + V(Thickness) / 2, clamp(V(UnitY), 30., 95.) + 6 + me.y + above) - me.y / 2 + V(BarY)}; // and below MPH
    if (n == 2)
      return {p.x + V(BrakeX), p.y + V(BrakeY)};
    if (n == 1)
      p.x += V(FuelX), p.y += V(FuelY);
    return n == 1 && apart ? p : Place{p.x + V(IconX), p.y + V(IconY)};
  }
  // A picture with its middle at p: layers of shapes, the lowest first. key(shape) names one.
  template <class K, class F> void picture(int slot, Place p, int w, int h, const vector<IconPictures::Layer> &layers, K key, F solid) {
    const double left = clamp(round(x + p.x * z - w / 2.), 0., max(0., double(d->viewport_width) - w)), // never off the screen
                 top = clamp(round(y + p.y * z - h / 2.), 0., max(0., double(d->viewport_height) - h));
    if (under) {
      for (auto &l : layers)
        if (!under->put(under->stamp(key(l.shape), w, h, [&](int i, int j) { return solid(l.shape, i, j); }), left + l.aside, top + l.aside, w, h, l.ink, alpha * l.much))
          under->full = true;
      return;
    }
    string name;
    for (auto &l : layers)
      name += key(l.shape) + ' ';
    const auto &made = iconPictures.get(slot, name, w, h, layers, solid);
    plate.parts.push_back({&made, int(left), int(top), made.made});
    backing.dab(made.outline, made.made, int(left), int(top), w, h);
  }
  void showPictures() {
    if (!plate.parts.empty() && !plate.draw(d, alpha))
      for (auto &p : plate.parts)
        drawPieces(d, p.slot->pieces, p.x, p.y, alpha);
    plate.parts.clear();
  }
  int aside() const { return max(1, int(lround(z))); } // of a shadow
  void word(Place p, double seen, bool electric) {
    const string said = W(electric ? "Battery" : "Fuel");
    const char *s = said.c_str();
    const Place size = iconSize(1); // the gauge is kept on the screen, so its word goes along
    auto kept = [&](double at, double from, double big, double all) {
      const double half = big * z / 2, px = from + at * z;
      return (max(half, min(px, all - half)) - from) / z;
    };
    p = {kept(p.x, x, size.x, d->viewport_width), kept(p.y, y, size.y, d->viewport_height)};
    const int was = current;
    const double full = alpha;
    use(V(InfoFont));
    alpha *= seen;
    const Place t = wordAt(p, width(s, V(FuelLabelSize)));
    text(t.x, t.y, s, V(FuelLabelSize), V(IconColor));
    alpha = full, current = was;
  }
  void gauge(Place p, double level, Tint ink, double seen) {
    const Place size = iconSize(1);
    const Gauge g{int(V(FuelStyle)), size.x * z, size.y * z, z};
    const double edge = 2;
    const int w = int(ceil(g.w + 2 * edge)), h = int(ceil(g.h + 2 * edge)), step = int(lround(sat(level) * Gauge::Steps));
    vector<IconPictures::Layer> layers;
    const double back = V(FuelBackAlpha) * seen;
    if (V(Shadow))
      layers.push_back({0, aside(), 0, back * .45});
    layers.push_back({0, 0, int(V(FuelBack)), back});
    if (V(Shadow) && g.style == FuelDial)
      layers.push_back({1, aside(), 0, seen * .45});
    layers.push_back({1, 0, ink, seen});
    picture(3, p, w, h, layers,
            [&](int shape) {
              char key[80];
              sprintf_s(key, shape ? "gauge %d %.2f %.2f at %d" : "gauge %d %.2f %.2f", g.style, g.w, g.h, step);
              return string(key);
            },
            [&](int shape, int i, int j) { return shape ? g.over(i + .5 - edge, j + .5 - edge, step) : g.back(i + .5 - edge, j + .5 - edge); });
  }
  void icon(IconKind k, Place p, double tall, double level, Tint ink, double seen) {
    const double unit = tall * z / Icon::Tall, edge = 2;
    const int w = int(ceil(Icon::Wide * unit + 2 * edge)), h = int(ceil(Icon::Tall * unit + 2 * edge)),
              step = V(IconLevels) && isfinite(level) ? int(ceil(sat(level) * Icon::Steps - .001)) : 0;
    vector<IconPictures::Layer> layers;
    if (V(Shadow))
      layers.push_back({0, aside(), 0, seen * .45});
    layers.push_back({0, 0, ink, seen});
    picture(k == EngineLight ? 0 : k == Handbrake ? 2 : 1, p, w, h, layers, [&](int) { return Icon::key(k, unit, step); },
            [&](int, int i, int j) { return Icon::of(k).solid(i, j, unit, edge, step); });
  }
  void icons(const Sample &s, double labelRight, double rpmLeft, double unitY) {
    // Little and nearly no fuel: where the game's own wheel by the map changes color.
    constexpr double Damaged = .75, Broken = .35, Low = .25, Empty = .1, Faint = .35;
    double health = s.health, fuel = s.fuel;
    if (s.icons) { // in the menu: something to see
      health = isfinite(health) ? health : .5;
      fuel = isfinite(fuel) ? fuel : .6;
    }
    auto ink = [](double v, double warn, double alert, double normal) {
      return Tint(int(v < alert ? V(IconAlert) : v < warn ? V(IconWarn) : normal));
    };
    // In the menu, what would be hidden right now is faint: there to be placed, but clearly off.
    auto seen = [&](bool shown) { return shown ? 1 : s.icons ? Faint : 0; };
    backing.element(V(BackingEngine));
    if (V(EngineIcon) && isfinite(health))
      if (const double on = seen(V(EngineIcon) == 2 || health < Damaged))
        icon(EngineLight, iconAt(0, labelRight, rpmLeft, unitY), V(IconSize), health, ink(health, Damaged, Broken, V(IconColor)), on);
    backing.element(V(BackingFuel));
    if (V(FuelIcon) && isfinite(fuel))
      if (const double on = seen(V(FuelIcon) == 2 || fuel < V(FuelBelow))) {
        const Place p = iconAt(1, labelRight, rpmLeft, unitY);
        if (named())
          word(p, on, s.electric);
        if (V(FuelStyle))
          gauge(p, fuel, V(FuelWarn) ? ink(fuel, Low, Empty, V(FuelFill)) : Tint(int(V(FuelFill))), on);
        else
          icon(s.electric ? Battery : FuelPump, p, V(IconSize), fuel, ink(fuel, Low, Empty, V(IconColor)), on);
      }
    backing.element(V(BackingBrake));
    if (V(BrakeIcon))
      if (const double on = seen(s.brake))
        icon(Handbrake, iconAt(2, labelRight, rpmLeft, unitY), V(BrakeSize), NAN, int(V(IconAlert)), on);
  }
  // ---- the gear ----
  static double gearRoom() { return V(GearSize) * (V(GearFrame) ? .56 : .42) + (V(GearFrame) ? 2 : 0); } // from its middle
  static Place gearAt() { return {288 + gearRoom() + V(GearX), 118 + V(GearY)}; } // right of the RPM
  static Gate gate() { return {max(1, motion.shifter.most ? motion.shifter.most : 6), V(StickLeft) != 0, V(StickSize)}; }
  static double stickWord() { return V(StickSize) * .22; }
  // Half of what the pattern takes up, with its letters.
  static Place stickRoom() {
    const double edge = max(V(StickThick) / 2, V(StickBall));
    return {gate().wide() / 2 + max(edge, V(StickLabels) ? stickWord() * .5 : 0), V(StickSize) / 2 + edge + (V(StickLabels) ? stickWord() + 2 : 0)};
  }
  static Place stickAt() {
    const Place room = stickRoom();
    Place p{};
    if (V(StickSpot) == 0) { // clear of icons that are there
      const double icons = V(IconSpot) == 2 ? max(V(EngineIcon) ? iconSize(0).x : 0, V(FuelIcon) && !V(FuelSpot) ? iconSize(1).x : 0) : 0;
      p = {16 - max(icons, V(BrakeIcon) && V(BrakeSpot) == 3 ? iconSize(2).x : 0) - room.x, 62};
    } else if (V(StickSpot) == 1)
      p = {max(unitEnd(), V(GearNumber) ? 288 + 2 * gearRoom() : 0) + 12 + room.x, 62}; // clear of the gear number
    else
      p = {110 + V(SpeedX), 81 - 64 * V(SpeedSize) / 80 - (V(IconSpot) == 3 ? V(IconSize) + 6 : 0) - 8 - room.y + V(SpeedY)};
    return {p.x + V(StickX), p.y + V(StickY)};
  }
  Tint gearInk(int gear, int own) const {
    Tint k(own);
    if (V(GearColorBy) == 1) {
      const double all[] = {V(GearR), V(GearN), V(Gear1), V(Gear2), V(Gear3), V(Gear4), V(Gear5), V(Gear6), V(Gear7)};
      k = Tint(int(all[clamp(gear + 1, 0, 8)]));
    } else if (V(GearColorBy) == 2)
      k = gradient(round(motion.bar * 32) / 32); // in steps, so its picture is not made anew all the time
    if (V(GearWarn) && motion.warn)
      k = Tint(int(V(Warning)));
    return k;
  }
  // A letter with the middle of its capitals at p.
  void letter(Place p, const char *s, double size, Tint k) { text(p.x - width(s, size) / 2, p.y + size * (cap() / 2 + Foot), s, size, k); }
  void gear() {
    const Shifter &now = motion.shifter;
    if (now.to == NoGear)
      return;
    const double flash = V(GearFlash) ? .75 * now.flash() : 0;
    const int was = current;
    auto kept = [&](double at, double from, double half, double all) { return (max(half * z, min(from + at * z, all - half * z)) - from) / z; }; // all of it stays on the screen
    use(V(GearFont));
    if (V(GearNumber)) {
      backing.element(V(BackingGear));
      Place p = gearAt();
      p = {kept(p.x, x, gearRoom(), d->viewport_width), kept(p.y, y, gearRoom(), d->viewport_height)};
      const Tint ink = mix(gearInk(now.to, int(V(GearColor))), 0xffffff, flash);
      letter(p, Shifter::name(now.to, now.most), V(GearSize), ink);
      if (V(GearFrame)) {
        const double half = gearRoom() * z, line_ = max(1., V(GearSize) * .055 * z), edge = 2;
        const int w = int(ceil(2 * half + 2 * edge)) / 2 * 2;
        vector<IconPictures::Layer> layers;
        if (V(Shadow))
          layers.push_back({0, aside(), 0, .45});
        layers.push_back({0, 0, ink, 1});
        picture(4, p, w, w, layers,
                [&](int) {
                  char key[60];
                  sprintf_s(key, "gear %d %.2f %.2f", int(V(GearFrame)), half, line_);
                  return string(key);
                },
                [&](int, int i, int j) {
                  const double a = abs(i + .5 - w / 2.), b = abs(j + .5 - w / 2.), round_ = V(GearFrame) == 1 ? half : half * .35, in = half - round_,
                               d = hypot(max(0., a - in), max(0., b - in)) + min(0., max(a, b) - in) - round_; // from the outer edge
                  return sat(.5 - d) * sat(d + line_ + .5);
                });
      }
    }
    if (V(GearStick)) {
      const Gate g = gate();
      const Place room = stickRoom();
      Place p = stickAt();
      p = {kept(p.x, x, room.x, d->viewport_width), kept(p.y, y, room.y, d->viewport_height)};
      const Tint grooves(int(V(StickColor))), ink = mix(gearInk(now.to, int(V(StickInk))), 0xffffff, flash);
      backing.element(V(BackingStick));
      const double thick = V(StickThick) * z, edge = 2;
      const int w = int(ceil(g.wide() * z + thick + 2 * edge)) / 2 * 2 + 2, h = int(ceil(g.tall * z + thick + 2 * edge)) / 2 * 2 + 2;
      vector<IconPictures::Layer> layers;
      if (V(Shadow))
        layers.push_back({0, aside(), 0, .45 * V(StickAlpha)});
      layers.push_back({0, 0, grooves, V(StickAlpha)});
      picture(5, p, w, h, layers,
              [&](int) {
                char key[80];
                sprintf_s(key, "gate %d %d %.2f %.2f", g.most, g.left, g.tall * z, thick);
                return string(key);
              },
              [&](int, int i, int j) { return sat(thick / 2 + .5 - z * g.off((i + .5 - w / 2.) / z, (j + .5 - h / 2.) / z)); });
      if (V(StickLabels)) {
        const double size = stickWord() / max(.3, cap()), off = max(V(StickThick) / 2, V(StickBall)) + 2 + stickWord() / 2, full = alpha;
        for (int n = -1; n <= g.most; n++)
          if (n) {
            const auto at = g.at(n);
            alpha = full * (n == now.to ? 1 : max(.35, V(StickAlpha)));
            letter({p.x + at.x, p.y + at.y + (at.y < 0 ? -off : off)}, Shifter::name(n, g.most), size, n == now.to ? ink : grooves);
          }
        alpha = full;
      }
      backing.element(false); // it runs in the grooves: no background of its own
      const auto at = g.between(now.from == NoGear ? now.to : now.from, now.to, now.way());
      const double r = V(StickBall) * z;
      const int side = int(ceil(2 * r + 2 * edge)) / 2 * 2;
      vector<IconPictures::Layer> ball;
      if (V(Shadow))
        ball.push_back({0, aside(), 0, .45});
      ball.push_back({0, 0, ink, 1});
      picture(6, {p.x + at.x, p.y + at.y}, side, side, ball,
              [&](int) {
                char key[40];
                sprintf_s(key, "knob %.2f", r);
                return string(key);
              },
              [&](int, int i, int j) { return sat(r + .5 - hypot(i + .5 - side / 2., j + .5 - side / 2.)); });
    }
    current = was;
  }
  // ---- up and down ----
  // Where the RPM line would be; beneath the texts when that is there.
  static Place climbAt() { return {30 + V(Width) / 2 + V(TrendX), (altitudeShown() ? 90 : 124) + V(TrendSize) / 2 + V(TrendY)}; } // a bigger one grows downwards
  void climb() {
    const Climb &now = motion.climbing;
    if (!now.lit())
      return;
    backing.element(false); // it blinks
    const Place at = climbAt();
    if (now.warn) {
      const int was = current;
      use(V(TrendFont));
      const string said = W(now.word());
      double size = V(TrendSize) * .9 / max(.3, cap()) * .75;
      // Between the street and the altitude there is room for PULL UP and a little more.
      size *= min(1., 1.15 * width("PULL UP", size) / width(said.c_str(), size));
      const double half = width(said.c_str(), size) / 2;
      Place p = at;
      p.x = (max(half * z, min(x + at.x * z, d->viewport_width - half * z)) - x) / z;
      letter(p, said.c_str(), size, int(now.way < 0 ? V(TrendPullColor) : V(TrendStallColor)));
      current = was;
      return;
    }
    // A shaft with a head, pointing up or down.
    const double tall = V(TrendSize) * z, half = tall * .36, neck = tall * .13, head = tall * .5, edge = 2;
    const int w = int(ceil(2 * half + 2 * edge)) / 2 * 2, h = int(ceil(tall + 2 * edge)) / 2 * 2;
    const int way = now.way;
    vector<IconPictures::Layer> layers;
    if (V(Shadow))
      layers.push_back({0, aside(), 0, .45});
    layers.push_back({0, 0, int(way < 0 ? V(TrendDown) : V(TrendUp)), 1});
    picture(7, at, w, h, layers,
            [&](int) {
              char key[40];
              sprintf_s(key, "climb %d %.2f", way, tall);
              return string(key);
            },
            [&](int, int i, int j) {
              const double a = abs(i + .5 - w / 2.), b = (way > 0 ? j + .5 : h - j - .5) - (h - tall) / 2, // from the tip
                           slope = half / head, lean = sqrt(1 + slope * slope);
              const double tip = min((b * slope - a) / lean, head - b), shaft = min({neck - a, b - head + 1, tall - b});
              return sat(max(tip, shaft) + .5);
            });
  }
  // The number shown: to the nearest 100, but a turning engine never shows 0.
  static double rounded(double rpm) { return V(RpmRound) && rpm > 0 ? max(100., floor(rpm / 100 + .5) * 100) : rpm; }
  Curve curve(const Sample &s) const {
    const double w = V(Width);
    Curve c{int(V(LineShape)), w, V(Incline) * .70710678, V(Softness), V(BumpHeight), motion.bar, motion.travel};
    if (s.electric && (c.shape == EngineWave || c.shape == EngineRumble))
      c.shape = SoftBend; // nothing turns over in there
    if (c.shape == EngineRumble)
      c.rumble = &Rumble::now(motion.bar, motion.work, motion.beat), c.travel = motion.roll;
    if (c.shape >= FirstPattern) {
      c.pattern = &Pattern::of({c.shape - FirstPattern, V(PatternLength), V(PatternSharp), V(PatternLean), V(PatternMix), V(PatternRatio), V(PatternEnds), V(BumpHeight), under ? Pattern::Gentle : Pattern::Steepest});
      c.revs = motion.drive(int(V(PatternGrow)), s.electric, 1), c.travel = motion.flow;
    }
    return c;
  }
  // The room all of it takes: the usual frame, and whatever was moved.
  struct Frame {
    double x0 = 20, y0 = 10, x1 = 320, y1 = 140;
    void add(double a, double b, double c, double e) { x0 = min(x0, a), y0 = min(y0, b), x1 = max(x1, c), y1 = max(y1, e); }
  };
  // The game cannot draw a background. With Beneath on there is none in the menu either, or it
  // would be gone when the menu closes.
  static bool backed() { return V(Backing) && !V(Beneath); }
  // The background's part of that. A shadow is next to nothing in its outer half.
  static double around() { return backed() ? V(BackingReach) * (V(BackingStyle) ? 1 : .4) : 0; }
  // How wide the unit is, about.
  static double unitWide() { return V(UnitSize) * (Han::in(W(unitName())) ? .72 * letters(W(unitName())).size() : unitNow() == 2 ? 3.4 : 2.4); }
  // Where MPH ends, about.
  static double unitEnd() {
    if (!V(UnitAttach))
      return 316 + V(UnitX) - clamp(V(UnitX), 160., 225.);
    return V(SpeedX) + V(UnitGapX) + (int(V(UnitCorner)) % 2 ? 196 + unitWide() : 30);
  }
  static Frame frame() {
    Frame r;
    const double sx = V(SpeedX), sy = V(SpeedY), bx = V(BarX), by = V(BarY), rise = V(Incline) * .70710678, end = 30 + V(Width),
                 wide = unitWide(), foot = V(TextY);
    if (sx || sy)
      r.add(25 + sx, 14 + sy, 200 + sx, 88 + sy);
    if (V(UnitAttach)) {
      const double a = V(UnitGapX) + sx, b = V(UnitGapY) + sy;
      const bool top = V(UnitCorner) < 2, right = int(V(UnitCorner)) % 2;
      r.add(a + (right ? 190 : 20 - wide), b + (top ? 14 : 86 - V(UnitSize)), a + (right ? 196 + wide : 130), b + (top ? 18 + V(UnitSize) : 90));
    } else if (V(UnitX) < 160 || V(UnitX) > 270 || V(UnitY) < 30 || V(UnitY) > 95)
      r.add(V(UnitX), V(UnitY) - V(UnitSize), V(UnitX) + wide, V(UnitY));
    if (V(Bar) && (bx || by))
      r.add(30 + bx, 100 - rise + by, end + rise + bx, 108 + by);
    if ((V(Numeric) || altitudeShown()) && (V(RpmX) || V(RpmY) || foot < 112 || foot > 150))
      r.add(end - 6 * V(RpmSize) + V(RpmX), foot - V(RpmSize) + V(RpmY), end + V(RpmX), foot + 4 + V(RpmY));
    if (motion.shifter.to != NoGear && V(GearNumber)) {
      const Place p = gearAt();
      r.add(p.x - gearRoom(), p.y - gearRoom(), p.x + gearRoom(), p.y + gearRoom());
    }
    if (motion.shifter.to != NoGear && V(GearStick)) {
      const Place p = stickAt(), room = stickRoom();
      r.add(p.x - room.x, p.y - room.y, p.x + room.x, p.y + room.y);
    }
    if (riding == Aircraft && V(Trend)) {
      const Place p = climbAt();
      const double half = V(TrendSize) * (V(TrendWarn) ? (V(Language) ? 2.5 : 2.2) : .5), tall = V(TrendSize) * .55;
      r.add(p.x - half, p.y - tall, p.x + half, p.y + tall);
    }
    if (V(Info) && (V(InfoX) || V(InfoY) || foot < 112 || foot > 150))
      r.add(30 + V(InfoX), foot - V(ContextSize) + V(InfoY), 30 + V(Width) * .7 + V(InfoX), foot + 4 + V(InfoY));
    return r;
  }
  // f: how far the RPM line reaches, from Motion::update.
  void paint(Sample s, double f) {
    if (V(FadeStopped))
      alpha *= 1 - sat((motion.still - V(Delay)) / V(Duration));
    if (alpha <= 0)
      return;
    type->full = alpha;

    // Behind everything: the background, then the big effects.
    if (!under && backed())
      backing.draw(d, x, y, int(V(BackingColor)), alpha * V(BackingShade), motion.step);
    else if (!under)
      backing.off(d);
    const Curve course = curve(s);
    if (!under && f >= 0 && V(Bar)) {
      living.reach = f;
      living.make(colors(), course.total(), motion.tint, motion.tilt);
      Show::Frame now{int(V(ColorMove)), motion.tint, f * course.total(), course.total(), motion.bar, motion.push, motion.quick, motion.kick, V(ColorWild), motion.step, !V(ColorPace)};
      if (now.style == ColorCycle && V(EqualizerBy) && V(ColorWild)) {
        if (!radio::tap::tried)
          radio::tap::hook(api, gameBase, gameSize);
        radio::want();
        const bool heard = radio::hear(now.band);
        const double want = heard || V(EqualizerBy) == 1;
        motion.radio += (want - motion.radio) * (1 - exp(-motion.step / .12));
        now.radio = float(motion.radio), now.force = float(V(EqualizerForce) / 50);
        now.tip += (now.whole - now.tip) * motion.radio; // the music has the whole line, whatever the revs
        if (const string text = radio::note(); !text.empty() && api.log)
          api.log(api.ctx, VISE_LOG_INFO, view(("Gaugeworks " + text).c_str()));
      }
      show.draw(d, course, now, x + (30 + V(BarX) + V(ColorX)) * z, y + (103 + V(BarY) + V(ColorY)) * z, z, alpha * V(ColorBright));
    }
    const string unit = W(unitName());
    // Letter by letter, but all of it in one look: the LED face has no Chinese.
    auto useUnit = [&] {
      wstring w = widen(unit);
      use(V(UnitFont));
      if (font())
        current = faceFor(font(), w);
    };
    useUnit();
    const auto unitLetters = letters(unit);
    double unitSize = V(UnitSize), labelWidth = 0;
    auto measure = [&] {
      labelWidth = -V(UnitSpacing);
      for (auto &c : unitLetters)
        labelWidth += width(c.c_str(), unitSize) + V(UnitSpacing);
    };
    measure();
    // A wide font may not push the unit into the digits: it gets smaller instead.
    if (double own = 0; this->own(unit.c_str())) {
      for (const char *c = unitName(); *c; c++) {
        char glyph[] = {*c, 0};
        own += plainWidth(glyph, V(UnitSize)) + V(UnitSpacing);
      }
      if (Han::in(unit)) // up to the end of the frame
        own = max(own, 316 - clamp(V(UnitX), 160., 225.));
      if (labelWidth > own) {
        unitSize *= max(.5, own / labelWidth);
        measure();
      }
    }
    // Up to its usual place a long label is kept inside the frame, and the digits stay clear of
    // it. Moved further than that, it goes where it is told.
    const double inside = 316 - labelWidth, usual = clamp(V(UnitX), 160., max(225., inside)), clear = max(120., min(usual, inside));
    const bool apart = V(UnitAttach) || V(UnitY) < 30 || V(UnitY) > 95; // not beside the digits
    double ux = clear + V(UnitX) - usual, uy = V(UnitY);
    use(V(SpeedFont));
    type->begin(Type::Speed);
    backing.element(V(BackingSpeed));
    x += V(SpeedX) * z, y += V(SpeedY) * z;
    digits(motion.shown, apart ? 1e4 : clear);
    x -= V(SpeedX) * z, y -= V(SpeedY) * z;
    if (V(UnitAttach)) { // at a corner of the number, however many digits it has
      const bool top = V(UnitCorner) < 2, right = int(V(UnitCorner)) % 2;
      const double lean = top ? taken.lean : 0;
      useUnit();
      ux = (right ? taken.right + lean + 6 : taken.left + lean - 6 - labelWidth) + V(SpeedX) + V(UnitGapX);
      uy = (top ? taken.top + unitSize * cap() : taken.foot) + unitSize * Foot + V(SpeedY) + V(UnitGapY);
    }
    type->begin(Type::Other);
    useUnit();
    backing.element(V(BackingUnit));
    vector<double> at;
    double pen = 0;
    for (auto &c : unitLetters) {
      at.push_back(pen * z);
      pen += width(c.c_str(), unitSize) + V(UnitSpacing);
    }
    if (own(unit.c_str()) || under || unitLetters.size() != unit.size() || !unitLabel.draw(d, unit, at, pen * z, V(UnitSize) * z, V(UnitSpacing) * z,
                        x + ux * z, y + (uy - V(UnitSize)) * z,
                        int(V(UnitColor)), alpha, V(Shadow), z))
      for (size_t i = 0; i < unitLetters.size(); i++)
        text(ux + at[i] / z, uy, unitLetters[i].c_str(), unitSize, V(UnitColor));
    double w = V(Width), end = 30 + w + V(RpmX), room = w;
    const double rpmY = V(TextY) + V(RpmY), infoX = 30 + V(InfoX), infoY = V(TextY) + V(InfoY);
    // The road name ends where the RPM number starts, as long as they stand side by side.
    const bool beside = abs(rpmY - infoY) < max(V(RpmSize), V(ContextSize));
    auto stop = [&](double left) {
      if (beside && left > infoX + 20)
        room = min(room, left - infoX);
    };
    x += V(BarX) * z, y += V(BarY) * z; // the line, and all that is on it
    if (f >= 0 && V(Bar)) {
      const Curve &c = course;
      Ribbon ribbon{d, x + 30 * z, y + 103 * z, z, alpha, under};
      const double whole = c.total(), tip = f * whole, thick = V(Thickness);
      backing.element(V(BackingBar));
      if (const int parts = int(ceil(whole / 3)); backing.on)
        for (int i = 0; i < parts; i++) {
          const double a = whole * i / parts, b = whole * (i + 1) / parts;
          backing.stick(ribbon.x + a * z, ribbon.y - c.up(a) * z, ribbon.x + b * z, ribbon.y - c.up(b) * z, thick * z);
        }
      // Beneath, pieces are counted: what the filled part hides is left out.
      const double hidden = under && alpha >= .999 ? max(0., tip - 30) : 0;
      const double flicker = motion.heat * V(Flicker) * (.5 + .5 * sin(motion.time * 72));
      auto close = [&](double u, double reach) { return exp(-pow((tip - u) / reach, 2)); };
      const Tint track(int(V(Track))), glow(int(V(GlowColor)));
      // From the bottom up: the empty line, the glow at its tip, the filled line.
      enum { Empty, Glow1, Glow2, Full };
      const bool hot = motion.heat && V(Glow);
      const Ribbon::Layer layers[] = {{hidden, whole, thick},
                                      {max(0., tip - 26), hot ? min(whole + 2, tip + 1.5) : 0, thick + 3},
                                      {max(0., tip - 26), hot ? min(whole + 2, tip + 3.5) : 0, thick + 7},
                                      {0, tip, thick}};
      const double streaks = V(Streaks), gap = V(StreakGap), lit = V(StreakLength);
      const bool left = motion.leftward();
      living.make(colors(), whole, motion.tint, motion.tilt);
      const double empty = V(TrackAlpha), glows = motion.heat * V(Intensity) * .7;
      ribbon.paint(c, layers, 4, [&](int layer, double u) {
        if (layer == Empty)
          return make_pair(track, empty);
        if (layer != Full)
          return make_pair(glow, glows * close(u, 13));
        Tint ink = living(u, whole);
        if (streaks) { // each has a bright head and a tail behind it
          const double way = (left ? motion.glide - u : u - motion.glide) / gap, part = way - floor(way),
                       tail = (part - (1 - lit)) / lit, head = sat((1 - part) * gap / 4);
          if (tail > 0)
            ink = mix(ink, 0xffffff, streaks * tail * tail * head);
        }
        return make_pair(ink, flicker ? 1 - flicker * close(u, 5) : 1.);
      });
      for (auto &n : motion.sparks.list) { // small squares on whole pixels, gone in a moment
        const double u = n.at * whole, left = n.age / n.life;
        const int side = max(1, int(lround(1.7 * z * (1 - .5 * left))));
        const float a = float(round(x + (30 + u + n.x) * z - side / 2.)), b = float(round(y + (103 - c.up(u) + n.y) * z - side / 2.));
        const Tint k = mix(int(V(SparkColor)), living(whole, whole), left);
        const double seen = alpha * (1 - left * left);
        if (under)
          under->put(under->stamp("spark " + to_string(side), side, side, [](int, int) { return 1.; }), a, b, side, side, k, seen);
        else
          d->draw_rect(d->ctx, a, b, float(side), float(side), k.r, k.g, k.b, float(seen), 0);
      }
    }
    if (V(Arrow) && (f >= 0 && motion.warn || s.arrow)) {
      double a = 30 + w + V(Incline) * .707107 + max({V(ArrowX), 8., V(ArrowSize) + 3}) + min(0., V(ArrowX) - 8), // clear of the line, unless it is to go back over it
             b = 103 + V(ArrowY), r = V(ArrowSize),
             o = V(Pulse) ? .72 + .28 * cos(motion.time * 6.283185 * V(Pulse))
                          : 1;
      if (under) {
        const double t = r * z, edge = 4;
        const int w = int(ceil(2 * t + 2 * edge)), h = int(ceil(t + 2 * edge));
        char key[48];
        sprintf_s(key, "arrow %.3f %.3f", t, z);
        vector<Sheet::Stroke> strokes{{edge, edge + t, edge + t, edge}, {edge + 2 * t, edge + t, edge + t, edge}};
        uint32_t id = under->stamp(key, w, h, [&](int i, int j) { return Sheet::covered(strokes, 2 * z, i + .5, j + .5); });
        under->put(id, round(x + (a - r) * z) - edge, round(y + (b - r * .5) * z) - edge, w, h, V(ArrowColor), alpha * o);
      } else
      for (int sign : {-1, 1})
      {
        backing.element(V(BackingArrow));
        line(a + sign * r, b + r * .5, a, b - r * .5, V(ArrowColor), 2, o);
        backing.stick(x + (a + sign * r) * z, y + (b + r * .5) * z, x + a * z, y + (b - r * .5) * z, 2 * z);
      }
    }
    x -= V(BarX) * z, y -= V(BarY) * z;
    use(V(RpmFont));
    backing.element(V(BackingRpm));
    // Nothing at all while the engine is off, or before there is anything to go by.
    const bool high = altitudeShown();
    if (high ? isfinite(s.altitude) : V(Numeric) && s.engine && !s.ev && s.running != 0 &&
        (isfinite(s.rpm) && s.rpm >= 0 || f >= 0 && isfinite(s.norm) && V(Estimate))) {
      char t[48];
      bool est = !isfinite(s.rpm) || s.rpm < 0;
      const string tag = W(!high ? "RPM" : V(AltUnits) ? "M" : "FT");
      if (high)
        sprintf_s(t, "%.0f %s", V(AltUnits) ? max(0., round(s.altitude)) : max(0., round(s.altitude * 3.28084 / 5) * 5), tag.c_str());
      else
        sprintf_s(t, "%s%.0f %s", est ? "~" : "",
                rounded(est ? sat(s.norm) * V(EstimateLimit) : s.rpm), tag.c_str());
      Tint k = mix(int(V(RpmColor)), int(V(Warning)), motion.heat * V(WarningTint));
      type->begin(Type::Rpm);
      if (own(t)) { // letter by letter: the number changes all the time
        double tail = width((" " + tag).c_str(), V(RpmSize)), tall = V(RpmSize) * cap();
        string figure(t, strlen(t) - tag.size() - 1);
        text(end, rpmY, tag.c_str(), V(RpmSize), k, 2);
        if (!number(figure, end - tail, rpmY - V(RpmSize) * Foot, tall, 0, faces[font()].lean, k))
          text(end - tail, rpmY, figure.c_str(), V(RpmSize), k, 2);
      } else
        text(end, rpmY, t, V(RpmSize), k, 2);
      type->begin(Type::Other);
      stop(end - width(t, V(RpmSize)) - 10);
    }
    // The handbrake's place beside the RPM is kept free, whatever the number is.
    const double rpmLeft = end - (high ? width(("88888 " + W("FT")).c_str(), V(RpmSize)) : V(Numeric) ? width(("8888 " + W("RPM")).c_str(), V(RpmSize)) : -7);
    if (V(BrakeIcon) && V(BrakeSpot) == 0 && !V(BrakeX) && !V(BrakeY))
      stop(iconAt(2, 0, rpmLeft).x - V(BrakeSize) * Icon::Wide / Icon::Tall / 2 - 6);
    icons(s, ux + labelWidth, rpmLeft, uy);
    gear();
    climb();
    showPictures();
    use(V(InfoFont));
    backing.element(V(BackingInfo));
    if (V(Info) && s.label[0]) {
      // Long names shrink first, down to 70%, and only then lose their end.
      double size = V(ContextSize), full = width(s.label, size);
      if (full > room) // beneath, in steps, so letters are not made anew for every name
        size *= max(.7, under ? floor(room / full * 10) / 10 : room / full);
      size_t len = strlen(s.label);
      while (len && width(s.label, size) > room + .01) {
        do {
          --len;
        } while (len && (s.label[len] & 192) == 128);
        s.label[len] = 0;
      }
      if (len)
        text(infoX, infoY, s.label, size, V(InfoColor));
    }
    if (!under)
      backing.finish(d, V(BackingReach), z, !V(BackingStyle));
    if (!under)
      for (int g : {Type::Speed, Type::Rpm, Type::Other})
        type->show(d, g);
  }
};
future<Document> job;
bool loading = false;
const char *status = "";
void disk(bool reload) {
  if (job.valid())
    return;
  loading = reload;
  status = "Working";
  try {
    job = async(launch::async, [reload, c = gathered()]() {
      if (reload)
        return readIni();
      Document doc;
      doc.ok = save(c);
      return doc;
    });
  } catch (...) {
    status = "Worker unavailable";
  }
}
#include "menu.hpp"
#include "ui.hpp"
#include "update.hpp"
// Letters on the sheet's pages. All of them are made ahead, in several sizes: about 100, so
// the usual limit would drop and remake one nearly every frame, each time a new page.
Type lowerType = [] { Type t; t.most = 600, t.sheet = true; return t; }();
// Makes the letters and digits ahead of time, a few per frame, by drawing sample
// text nowhere. True when all are there.
bool warm(Canvas c, const Status &known) {
  static Config made;
  static double size = 0;
  static int step = 0, craft = Cars;
  if (craft != riding || size != c.z || memcmp(made.v, cfg.v, sizeof cfg.v))
    made = cfg, size = c.z, craft = riding, step = 0;
  if (sheet.crowded()) {
    lowerType.items.clear();
    sheet.reset();
    step = 0;
  }
  if (step >= 20)
    return true;
  const int shown = motion.shown;
  const Shifter gears = motion.shifter;
  const Climb climbs = motion.climbing;
  Sample s;
  s.id = 1;
  sheet.dry = true;
  c.alpha = 1;
  motion.shifter = {}, motion.shifter.to = motion.shifter.from = step < 18 ? step - 1 : 1, motion.shifter.most = step < 18 ? 16 : 1;
  motion.climbing = {};
  if (riding == Aircraft && V(Trend))
    motion.climbing.way = step % 2 ? 1 : -1, motion.climbing.warn = step % 4 > 1;
  if (step < 10) {
    motion.shown = step * 111;
    s.rpm = step * 1111, s.altitude = s.rpm / (V(AltUnits) ? 1 : 3.28084);
  } else {
    motion.shown = Dashes;
    for (int i = 0; i < 10; i++)
      if (int ch = 33 + (step - 10) * 10 + i; ch < 127)
        s.label[i] = char(ch);
  }
  s.icons = true, s.health = known.health, s.fuel = known.fuel, s.electric = electricCar;
  c.paint(s, step < 10 ? 0 : -1);
  motion.shown = shown, motion.shifter = gears, motion.climbing = climbs;
  sheet.dry = false;
  return ++step >= 20;
}
void hud(void *, const vise_draw_api_v1 *d) {
  if (!d || d->size < offsetof(vise_draw_api_v1, draw_text_px) ||
      !d->draw_text || !d->measure_text || !d->draw_line || !d->draw_rect ||
      !d->draw_rect_outline)
    return;
  struct Leave { // whatever ends this frame early also clears what the game draws
    ~Leave() {
      if (!sheet.touched) {
        lock_guard<mutex> lock(gate);
        sheet.clear();
      }
      sheet.touched = false;
    }
  } leave;
  using Clock = chrono::steady_clock;
  static auto then = Clock::now();
  auto now = Clock::now();
  double dt = min(.25, chrono::duration<double>(now - then).count());
  then = now;
  clockNow = chrono::duration<double>(now.time_since_epoch()).count();
  lastDraw = GetTickCount64();
  // The script needs the game's base address to look up street names.
  // Repeated, because the script can load later or be reloaded.
  static uint64_t baseSent = 0;
  if (gameBase && api.emit_event && lastDraw - baseSent > 2000) {
    baseSent = lastDraw;
    const string text = to_string(gameBase);
    api.emit_event(api.ctx, view("speedometer.v1.base"), {text.data(), text.size()}, 0);
    const string where = V(Beneath) ? to_string(uint64_t(&board)) : "0";
    api.emit_event(api.ctx, view("speedometer.v1.board"), {where.data(), where.size()}, 0);
  }
  vector<KeyPress> keys;
  {
    lock_guard<mutex> lock(keyGate);
    keys.swap(keyQueue);
  }
  for (auto &k : keys) {
    pad::hints = false;
    press(k);
  }
  double pace;
  {
    lock_guard<mutex> lock(gate);
    pace = live.id ? live.speed : 0;
  }
  // With the menu open the game does not get the stick, so it may steer the menu.
  pad::poll(!(pace > 1) || (menu && guard::shared()->owner));
  pump();
  guard::tick();
  guard::menu(menu);
  double W = d->viewport_width, H = d->viewport_height,
         u = min(H / 1080, W / 1280);
  if (u <= 0)
    return;
  update::toast.show(d, u, dt);
  Sample s;
  const char *source = telemetry.load();
  int craft = Cars; // what the player is in
  {
    lock_guard<mutex> lock(gate);
    if (now - sampled <= chrono::seconds(1)) {
      s = live;
      if (s.id && isfinite(revs) && now - revved <= chrono::seconds(1)) {
        s.rpm = revs;
        s.limit = redline;
        s.norm = min(1., revs / redline);
      }
      // Not what was said about the last car.
      if (s.id && now - statusAt <= chrono::seconds(1) && statusAt >= boarded - chrono::milliseconds(50))
        s.health = statusNow.health, s.fuel = statusNow.fuel, s.brake = statusNow.brake, s.running = statusNow.running;
      s.electric = s.id && electricCar;
      if (s.id && now - craftAt <= chrono::seconds(1))
        craft = craftNow.kind, s.altitude = V(AltFrom) ? craftNow.ground : craftNow.sea, s.climb = craftNow.climb, s.plane = craftNow.plane;
      if (const auto gear = gearbox::now(); s.id)
        s.slot = gear.to, s.slots = gear.most;
      int want = int(V(Info));
      if (s.id && want && now - named <= chrono::seconds(2))
        strncpy_s(s.label, names[want - 1].c_str(), _TRUNCATE);
    } else
      source = "Waiting for Gaugeworks.luau";
  }
  // With the menu open there is always something to look at: the live speed when
  // driving, otherwise a sample. Effects always sweeps, since most of them only
  // show near the redline. RPM line sweeps while the car stands: an idling engine shows nothing.
  bool driving = s.id && isfinite(s.speed);
  static bool standing = false;
  standing = driving && abs(s.speed) < (standing ? 2 : 1);
  if (!menu)
    wear(ownLook(craft) ? craft : Cars);
  else if (!ownLook(looks.worn)) // the file was reloaded, and says so
    wear(Cars);
  // In the menu it is what the settings are for, whatever the player sits in.
  riding = !menu ? craft : looks.worn != Cars ? looks.worn : ownLook(craft) ? Cars : craft;
  if (menu && tab == Position && looks.worn == Cars && focusedOn("Climb arrow"))
    riding = Aircraft;
  if (menu && tab == Other && looks.worn == Cars)
    riding = focusedOn("Aircraft") || focusedOn("Climb arrow") ? Aircraft : focusedOn("Boats") ? Boats : riding;
  s.icons = menu && (tab == IconTab || tab == Position), s.arrow = menu && tab == Position && focusedOn("Shift arrow");
  bool sample = menu && (!driving || riding != craft || tab == Effects ||
                         tab == RpmBar && (standing || !isfinite(s.norm)) || tab == GearTab && (s.slot == NoGear || s.slots == 1 && !V(GearSingle)));
  type.sweep(d);
  drawMenu(d, u, dt, source, driving && !sample, driving);
  type.show(d, Type::Menu); // nothing is left, but it notices when the menu is closed
  if (!V(Enabled) || menu && !preview)
    return;
  if (sample) {
    s = {};
    s.id = UINT64_MAX - (tab >= Position);
    s.speed = 36;
    s.icons = tab == IconTab || tab == Position, s.arrow = tab == Position && focusedOn("Shift arrow"), s.health = 1, s.fuel = .6;
    if (tab >= Position) {
      double r = .5 + .5 * sin(motion.time * 1.8);
      s.norm = r;
      s.rpm = r * 7200;
      s.gear = 3;
      if (tab == RpmBar) { // what the selected setting is about
        s.speed = 36 + 4 * sin(motion.time * 1.8);
        if (const double part = fmod(motion.time, 1.8) / 1.8; focusedOn("Movement"))
          s.gear = 1 + int(motion.time / 1.8) % 5, s.norm = .55 + .4 * part, s.rpm = s.norm * 7200;
      }
      s.top = 6;
      static const int run[] = {0, 1, 2, 3, 4, 5, 6, 5, 4, 3, 2, 1, 0, -1};
      s.slots = 6, s.slot = tab == GearTab ? run[int(motion.time / 1.1) % size(run)] : 3;
      static const char *const samples[] = {"", "Ocean Dr", "Vice-Dale County", "Vapid", "Vapid Dominator GT", "Dominator GT"};
      strcpy_s(s.label, samples[int(V(Info))]);
      if (riding != Cars)
        s.slot = NoGear, s.slots = 0;
    }
    s.altitude = 380 + 60 * sin(motion.time * .7);
    // Slowly down to PULL UP, then up to STALL.
    const double part = fmod(motion.time, 16) / 8;
    s.plane = true, s.climb = part < 1 ? -1.15 * part * V(TrendPull) : 1.15 * (part - 1) * V(TrendStall);
  }
  if (!menu)
    hiddenBy = "";
  if (!s.id || !isfinite(s.speed)) {
    motion = {};
    return;
  }
  if (s.paused && V(HidePaused) || s.scene)
    return;
  double z = u * V(Scale), w = W - 320 * z, h = H - 155 * z;
  int a = int(V(Anchor));
  double x = a == 4  ? w / 2
             : a % 2 ? w - u * V(MarginX)
                     : u * V(MarginX),
         y = a == 4   ? h / 2
             : a >= 2 ? h - u * V(MarginY)
                      : u * V(MarginY);
  x = clamp(x + u * V(X), 0., w);
  y = clamp(y + u * V(Y), 0., h);
  // CanvasAPI, when installed, finds the place: clear of other mods, notices and the phone.
  double given = 1;
  const bool shared = !menu && canvasapi::active();
  if (shared) {
    static canvasapi::Spot spot{"speedometer", "Gaugeworks"};
    auto [x0, y0, x1, y1] = Canvas::frame();
    for (int n = 0; n < 3; n++) // icons outside of that belong to it too
      if (n == 0 ? V(EngineIcon) : n == 1 ? V(FuelIcon) : V(BrakeIcon)) {
        const auto at = Canvas::iconAt(n, Canvas::unitEnd(), 190 + V(RpmX));
        const double tall = Canvas::iconSize(n).y / 2, wide = Canvas::iconSize(n).x / 2;
        x0 = min(x0, at.x - wide), x1 = max(x1, at.x + wide), y0 = min(y0, at.y - tall), y1 = max(y1, at.y + tall);
        if (n == 1 && Canvas::named()) {
          const double size = V(FuelLabelSize), about = size * Canvas::wordWide(s.electric);
          const auto t = Canvas::wordAt(at, about);
          x0 = min(x0, t.x), x1 = max(x1, t.x + about), y0 = min(y0, t.y - size * .8), y1 = max(y1, t.y + size * .25);
        }
      }
    const double more = Canvas::around();
    x0 -= more, y0 -= more, x1 += more, y1 += more;
    const auto p = spot.place(x + x0 * z, y + y0 * z, (x1 - x0) * z, (y1 - y0) * z);
    x = p.x - x0 * z, y = p.y - y0 * z, given = p.alpha;
    if (given <= 0) {
      hiddenBy = "Was hidden by CanvasAPI";
      return;
    }
  }
  bool covered = false;
  static bool beneath = false; // the game is drawing it
  if (V(MakeRoom) && !menu && !(shared && V(MakeRoom) == 1)) {
    const double more = Canvas::around();
    const auto room = Canvas::frame();
    const double x0 = x + (room.x0 - more) * z, y0 = y + (room.y0 - more) * z, x1 = x + (room.x1 + more) * z, y1 = y + (room.y1 + more) * z;
    // Beneath, boxes and pictures cover it by themselves; bare text would mix with it.
    static ui::Watch watch;
    covered = watch.covers(gameBase, {x0 / W, y0 / H, x1 / W, y1 / H}, clockNow, beneath);
    lock_guard<mutex> lock(gate);
    const auto &c = coverNow;
    if (now - covered_at <= chrono::seconds(1)) {
      bool always = V(MakeRoom) == 2;
      covered |= c.w > 0 && c.h > 0 && (always || c.x * W < x1 && (c.x + c.w) * W > x0 && c.y * H < y1 && (c.y + c.h) * H > y0);
      // Where a message is comes from the game's interface; without that, any counts.
      covered |= c.message == 1 && (always || !ui::working);
    }
  }
  if (covered)
    hiddenBy = "Was hidden by a pop-up";
  Canvas over{d, x, y, z, V(Opacity) * given * room.update(covered, dt)};
  double f = motion.update(s, dt);
  if (!sample)
    ignition.update(s.ride, s.running, s.speed, dt);
  else if (focusedOn("Engine start")) // in the menu: over and over, with a pause
    ignition.show(min(1., fmod(motion.time, V(StartTime) + .8) / V(StartTime)));
  else
    ignition.clear();
  if (ignition.dashes)
    motion.shown = Dashes;
  else
    motion.shown = max(motion.shown, int(lround(ignition.sweep)));
  if (ignition.active() || menu) // no fading away from someone who is setting it up
    motion.still = 0;
  if (ignition.waiting || ignition.blip > 0)
    f = max({f, ignition.blip, 0.});
  if (altitudeShown())
    f = -1, s.arrow = false; // no line
  beneath = false;
  if (V(Beneath) && !menu && !sample) {
    lock_guard<mutex> lock(gate);
    if (sheet.alive()) {
      Canvas lower = over;
      lower.d = sheet.calls(d);
      lower.under = &sheet;
      lower.type = &lowerType;
      sheet.begin(W, H);
      if (warm(lower, {s.health, s.fuel, s.brake})) {
        lower.paint(s, f);
        beneath = sheet.end();
      }
      lowerType.sweep(lower.d);
    }
  }
  if (!beneath)
    over.paint(s, f);
  else
    backing.off(d);
}
vise_handle_t t{}, h{}, k{}, b{};
vise_handle_t carEvent{}, revEvent{}, padEvent{}, nameEvent{}, coverEvent{}, underEvent{}, electricEvent{}, statusEvent{}, gearEvent{}, craftEvent{};
void stop() {
  if (vise_handle_valid(k))
    api.unregister_key(api.ctx, k);
  if (vise_handle_valid(h))
    api.unregister_hud(api.ctx, h);
  if (vise_handle_valid(t))
    api.unsubscribe_event(api.ctx, t);
  if (vise_handle_valid(carEvent))
    api.unsubscribe_event(api.ctx, carEvent);
  if (vise_handle_valid(revEvent))
    api.unsubscribe_event(api.ctx, revEvent);
  if (vise_handle_valid(electricEvent))
    api.unsubscribe_event(api.ctx, electricEvent);
  if (vise_handle_valid(statusEvent))
    api.unsubscribe_event(api.ctx, statusEvent);
  if (vise_handle_valid(gearEvent))
    api.unsubscribe_event(api.ctx, gearEvent);
  if (vise_handle_valid(craftEvent))
    api.unsubscribe_event(api.ctx, craftEvent);
  if (vise_handle_valid(nameEvent))
    api.unsubscribe_event(api.ctx, nameEvent);
  if (vise_handle_valid(coverEvent))
    api.unsubscribe_event(api.ctx, coverEvent);
  if (vise_handle_valid(underEvent))
    api.unsubscribe_event(api.ctx, underEvent);
  if (vise_handle_valid(padEvent))
    api.unsubscribe_event(api.ctx, padEvent);
  if (vise_handle_valid(b))
    api.unregister_tick(api.ctx, b);
  show.stop();
  radio::stop(api);
  backing.stop();
  if (job.valid())
    job.wait();
  if (dirty)
    save(gathered());
  dirty = false;
  k = h = t = b = carEvent = revEvent = padEvent = nameEvent = coverEvent = underEvent = electricEvent = statusEvent = gearEvent = craftEvent = {};
}
} // namespace
extern "C" IMAGE_DOS_HEADER __ImageBase;
VISE_PLUGIN_ENTRY(const vise_host_api_v1 *host, vise_plugin_info_v1 *info) {
  if (!info || !host || host->abi_major != 1 || host->abi_minor < 6 ||
      host->size < offsetof(vise_host_api_v1, unregister_key) + sizeof(void *))
    return VISE_ERR_ABI_MISMATCH;
  memcpy(&api, host, min<size_t>(sizeof api, host->size));
  *info = {sizeof(*info),         1, 6, view(NAME), view(VERSION),
           view("Gaugeworks")};
  if (!api.subscribe_event || !api.register_hud || !api.register_key ||
      !api.unsubscribe_event || !api.unregister_hud || !api.unregister_key)
    return VISE_ERR_NOT_SUPPORTED;
  vise_target_image_info_v1 image{sizeof image};
  gameBase = api.target_image && !api.target_image(api.ctx, &image) ? image.base_address : 0;
  gameSize = gameBase ? image.image_size : 0;
  wchar_t path[32768];
  if (!GetModuleFileNameW((HMODULE)&__ImageBase, path, size(path)))
    return VISE_ERR_INTERNAL;
  try {
    file = settingsFile(path);
    adoptSettings(path);
    if (!fs::exists(file))
      save(Config{});
    apply(readIni());
  } catch (...) {
    return VISE_ERR_INTERNAL;
  }
  if (api.subscribe_event(api.ctx, view("speedometer.v1.mps"), receive, nullptr,
                          &t) ||
      api.register_hud(api.ctx, hud, nullptr, &h) ||
      api.register_key(api.ctx, key, nullptr, &k)) {
    stop();
    return VISE_ERR_UNAVAILABLE;
  }
  guard::install();
  if (V(CheckForUpdates))
    update::start();
  // Optional: without it every car uses the general curve.
  api.subscribe_event(api.ctx, view("speedometer.v1.car"), receiveCar, nullptr,
                      &carEvent);
  // Optional: without it the RPM bar stays hidden.
  api.subscribe_event(api.ctx, view("speedometer.v1.rpm"), receiveRevs, nullptr,
                      &revEvent);
  // Optional: without it every car counts as having an engine.
  api.subscribe_event(api.ctx, view("speedometer.v1.electric"), receiveElectric, nullptr,
                      &electricEvent);
  // Optional: without it there are no icons.
  api.subscribe_event(api.ctx, view("speedometer.v1.status"), receiveStatus, nullptr,
                      &statusEvent);
  // Optional: without it everything is a car.
  api.subscribe_event(api.ctx, view("speedometer.v1.craft"), receiveCraft, nullptr,
                      &craftEvent);
  // Optional: without it there is no gear.
  api.subscribe_event(api.ctx, view("speedometer.v1.vehicle"), gearbox::receive, nullptr,
                      &gearEvent);
  // Optional: without it the info line stays empty.
  api.subscribe_event(api.ctx, view("speedometer.v1.info"), receiveNames, nullptr,
                      &nameEvent);
  // Optional: without it the speedometer stays up during calls.
  api.subscribe_event(api.ctx, view("speedometer.v1.cover"), receiveCover, nullptr,
                      &coverEvent);
  // Optional: without it the overlay draws, above the game's pop-ups.
  api.subscribe_event(api.ctx, view("speedometer.v1.under"), receiveUnder, nullptr,
                      &underEvent);
  // Optional: without it the menu has no controller support.
  api.subscribe_event(api.ctx, view("speedometer.v1.pad"), pad::receive, nullptr,
                      &padEvent);
  // Optional: without it the menu works but the game also sees its keys.
  if (api.register_tick && api.unregister_tick)
    api.register_tick(api.ctx, blockTick, nullptr, &b);
  return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1 *) { stop(); }



