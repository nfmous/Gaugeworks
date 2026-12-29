#include "hud.cpp"
#include <set>
#include <cassert>
#include <map>
namespace {
}
vise_event_fn stepFn, carFn, revFn, padFn, coverFn;
vise_key_fn pressFn;
vise_hud_fn drawFn;
int lines, unloads;
bool painting;
std::map<std::pair<int, int>, float> pixels;

bool driving = true;
Mouse fakeMouse;
void tap(unsigned vk, unsigned mods = 0) { press({vk, mods}); }
void settle() { // finish background work
  for (int i = 0; i < 3; i++) {
    if (job.valid())
      job.wait();
    pump();
  }
}
void focusOn(const char *name) {
  for (auto &m : meta)
    if (string_view(m.name) == name) {
      setTab(m.tab);
      openSection[tab] = -1;
      for (auto &r : rowsOf(tab))
        if (r.header && string_view(r.m->section) == m.section)
          openSection[tab] = r.section;
      openInner = -1;
      for (auto &r : rowsOf(tab))
        if (*m.inner && r.header && r.inner >= 0 && string_view(r.m->inner) == m.inner)
          openInner = r.inner;
    }
  auto rows = rowsOf(tab);
  for (int r = 0; r < int(rows.size()); r++)
    if (!rows[r].header && string_view(rows[r].m->name) == name)
      focusRow = r;
}
string esc(string s) {
  string o;
  for (char c : s)
    o += c == '<' ? "&lt;" : c == '&' ? "&amp;" : string(1, c);
  return o;
}
double gdiWidth(string_view s, double px, int weight) {
  static HDC dc = CreateCompatibleDC(nullptr);
  static HFONT f[2] = {CreateFontA(-100, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "Segoe UI"),
                       CreateFontA(-100, 0, 0, 0, 600, 0, 0, 0, 0, 0, 0, 0, 0, "Segoe UI")};
  SelectObject(dc, f[weight ? 1 : 0]);
  SIZE z{};
  const wstring w = widen(string(s));
  GetTextExtentPoint32W(dc, w.data(), int(w.size()), &z);
  return z.cx * px / 100;
}
ofstream svg;
// What Gaugeworks.luau and the game do with the sheet: take the pages, draw the frame.
map<uint32_t, pair<pair<int, int>, vector<uint8_t>>> gamePages;
void takePages() {
  string answer = to_string(max(1u, board.latest.load()));
  for (auto &p : board.pages)
    if (p.id) {
      assert(p.bytes == p.w * p.h * 4);
      auto &g = gamePages[p.id];
      g.first = {p.w, p.h};
      g.second.assign((uint8_t *)p.at, (uint8_t *)p.at + p.bytes);
      answer += " " + to_string(p.id);
    }
  receiveUnder(nullptr, {}, view(answer.c_str()));
}
vector<float> gameFrame(int W, int H, double shade) {
  vector<float> out(size_t(W) * H * 3, float(shade));
  auto &f = board.frames[board.latest % Board::Frames];
  assert(f.seq == board.latest);
  for (uint32_t i = 0; i < f.count; i++) {
    auto &q = f.list[i];
    auto &[size, px] = gamePages.at(q.page);
    double w = q.w * W, h = q.h * H, x0 = q.x * W - w / 2, y0 = q.y * H - h / 2;
    for (int y = max(0, int(floor(y0))); y < min(H, int(ceil(y0 + h))); y++)
      for (int x = max(0, int(floor(x0))); x < min(W, int(ceil(x0 + w))); x++) {
        double a = (x + .5 - x0) / w, b = (y + .5 - y0) / h; // pixel middles, as a graphics card does
        if (a < 0 || a >= 1 || b < 0 || b >= 1)
          continue;
        double u = (q.u1 + (q.u2 - q.u1) * a) * size.first - .5, v = (q.v1 + (q.v2 - q.v1) * b) * size.second - .5, c = 0;
        int iu = int(floor(u)), iv = int(floor(v));
        for (int j = 0; j < 2; j++)
          for (int k = 0; k < 2; k++) {
            int tx = clamp(iu + k, 0, size.first - 1), ty = clamp(iv + j, 0, size.second - 1);
            c += px[(size_t(ty) * size.first + tx) * 4 + 3] / 255. * (k ? u - iu : 1 - u + iu) * (j ? v - iv : 1 - v + iv);
          }
        c *= (q.rgba >> 24) / 255.;
        for (int k = 0; k < 3; k++) {
          float &o = out[(size_t(y) * W + x) * 3 + k];
          o = float(o * (1 - c) + c * (q.rgba >> (8 * k) & 255) / 255.);
        }
      }
  }
  return out;
}
void bmp(const char *name, const vector<float> &p, int W, int x0, int y0, int w, int h) {
  int stride = (w * 3 + 3) / 4 * 4;
  BITMAPFILEHEADER f{0x4D42, DWORD(54 + stride * h), 0, 0, 54};
  BITMAPINFOHEADER b{40, w, -h, 1, 24};
  ofstream o(name, ios::binary);
  o.write((char *)&f, 14), o.write((char *)&b, 40);
  for (int y = 0; y < h; y++) {
    vector<char> r(stride);
    for (int x = 0; x < w; x++)
      for (int k = 0; k < 3; k++)
        r[x * 3 + 2 - k] = char(lround(p[(size_t(y + y0) * W + x + x0) * 3 + k] * 255));
    o.write(r.data(), stride);
  }
}
// No argument runs everything. "s" stops after the screens, "m" skips them and "p" is the
// places of all elements alone, so the three can run side by side.
#include "test_radio.hpp"
#include "test_position.hpp"
#include "test_settings.hpp"
#include "test_gear.hpp"
#include "test_craft.hpp"
#include "test_language.hpp"
int main(int argc, char **argv) {
  const char part = argc > 1 ? argv[1][0] : 0;
  if (part == 'p')
    return testSettings(argc > 2 ? argv[2] : "dist/plugins/Gaugeworks.asi"), testPosition(1), testGear(), testCraft(), puts("Passed places"), 0;
  if (part == 'l')
    return testLanguage(), puts("Passed language"), 0;
  if (part >= '4' && part <= '7')
    return testPosition(2, part - '4'), puts("Passed places in the game"), 0;
  if (part >= '0' && part <= '3')
    return testPosition(4 << (part - '0')), puts("Passed attached"), 0;
  file = "dist/plugins/Gaugeworks.ini";
  if (part != 'm') {
    Config quiet; // the tests leave GitHub alone
    quiet.v[Config::index("CheckForUpdates")] = 0;
    assert(save(quiet));
  }
  file = "test-" + to_string(GetCurrentProcessId()) + ".ini";
  {
    ofstream f(file);
    f << "[General]\nfSpeedMultiplier = 9\nScale = 42\nUnits = "
         "nan\n[Palette]\nStart = #abccde\n";
  }
  cfg = readIni().config;
  assert(V(fSpeedMultiplier) == 2 && V(Units) == 0 && V(Start) == 0xabccde);
  assert(save(cfg) && readIni().extra.find("Scale") != string::npos);
  // Autosave, then reload over an unsaved change.
  assign(Config::index("Units"), 1);
  clockNow = dirtyAt + 1;
  settle();
  assert(!dirty && readIni().config.v[Config::index("Units")] == 1);
  V(Units) = 0;
  tap(120);
  settle();
  assert(V(Units) == 1);
  fs::remove(file);
  cfg = {};
  assert(V(SpeedCurve) == 2); // default: real-life top speeds
  {
    auto at = [](double mph) { return speed(mph / 2.236936); };
    auto car = [](const char *n) { receiveCar(nullptr, {}, view(n)); };
    // Each known car reads its real top speed at its game top speed, then 1:1.
    car("17130236");
    assert(speed(76.582466) == 236 && at(176.3) == 241 && at(65) == 65);
    car("12890190.0");
    assert(speed(57.62236) == 190);
    for (const char *n : {"17130236", "13820155", "10570112", "12890190", "9960137", "0"}) {
      car(n);
      int last = 0;
      for (double v = 0; v < 400; v += .25) {
        assert(at(v) >= last && at(v) - last <= 2);
        last = at(v);
      }
      assert(at(60) == 60 && last > 398);
    }
    for (const char *n : {"17130236", "x", "", "-5", "1e99", "nan", "100236", "17130001"}) {
      car("17130236");
      car(n); // junk is ignored, out-of-range specs clear the car
      assert(carSpec == 17130236 || carSpec == 0);
    }
    car("0");
    assert(at(27) == 25 && at(63) == 63 && at(70) == 71 && at(90) == 97 && at(150) == 203);
    V(SpeedCurve) = 1;
    assert(speed(76.582466) == 171 && speed(200) == 447);
    V(SpeedCurve) = 2;
    // Idle jitter stays 0; 2 opens it, 1 then shows on the way down.
    Motion q;
    Sample j;
    j.id = 1;
    auto show = [&](double mph) {
      j.speed = mph / 2.236936;
      q.update(j, .1);
      return q.shown;
    };
    for (int i = 0; i < 20; i++)
      assert(show(i % 2 ? 1.1 : .2) == 0);
    assert(q.still > 1.9); // and still counts as stopped for the fade
    assert(show(2.1) == 2 && show(1.1) == 1 && show(.2) == 0 && show(1.1) == 0);
    V(Units) = 1;
    assert(show(1.2) == 0 && show(2) == 3 && show(1.2) == 2);
    V(Units) = 0;
    V(SteadyZero) = 0;
    show(0);
    assert(show(1.1) == 1);
    V(SteadyZero) = 1;
  }
  V(SpeedCurve) = 0;
  assert(speed(-10) == 22 && speed(.1) == 0);
  V(Units) = 1;
  V(fSpeedMultiplier) = .5;
  assert(speed(-10) == 18);
  V(fSpeedMultiplier) = 1.05;
  assert(speed(10) == 38);
  cfg = {};
  Sample s;
  s.id = 1;
  s.rpm = 6000;
  s.limit = 6100;
  s.gear = 2;
  s.top = 4;
  s.speed = 30;
  Motion m;
  assert(m.update(s, .02) > .95 && m.warn);
  s.gear = 4;
  m.update(s, .02);
  m.update(s, .02);
  assert(!m.warn);
  s.gear = 2;
  s.reverse = true;
  m.update(s, .02);
  m.update(s, .02);
  assert(!m.warn);
  s.ev = true;
  assert(m.update(s, .02) < 0);
  s.ev = false;
  s.engine = false;
  assert(m.update(s, .02) < 0);
  s.engine = true;
  s.id = 2;
  s.rpm = 0;
  assert(m.update(s, .02) == 0);
  for (int fps : {30, 60, 144}) {
    Motion a;
    s.norm = 0;
    a.update(s, .01);
    s.norm = .7;
    for (int i = 0; i < fps; i++)
      a.update(s, 1. / fps);
    assert(abs(a.bar - .7) < 1e-8);
  }
  V(Theme) = 1;
  assert(gradient(.9).g == gradient(0).g && gradient(1).g < .2);
  cfg = {};
  { // The RPM number: the nearest 100, and at least 100 while it turns.
    for (auto [in, out] : {pair{0., 0.}, {5., 100.}, {100., 100.}, {149., 100.}, {150., 200.}, {151., 200.}, {6449., 6400.}, {6450., 6500.}})
      assert(Canvas::rounded(in) == out);
    V(RpmRound) = 0;
    assert(Canvas::rounded(151) == 151);
    cfg = {};
    receiveStatus(nullptr, {}, view("\"0.500 0.250 1\""));
    assert(statusNow.health == .5 && statusNow.fuel == .25 && statusNow.brake);
    for (const char *bad : {"", "\"", "\"1 2\"", "junk", "\"a b c\""})
      receiveStatus(nullptr, {}, view(bad));
    assert(statusNow.health == .5);
    receiveStatus(nullptr, {}, view("\"-1.000 7 0\""));
    assert(isnan(statusNow.health) && isnan(statusNow.fuel) && !statusNow.brake);
    // A fuller tank is a fuller picture, and nothing sticks out of the grid.
    for (auto k : {EngineLight, FuelPump, Battery, Handbrake}) {
      double last = -1;
      for (int level = 0; level <= (k == Handbrake ? 0 : Icon::Steps); level++) {
        double sum = 0;
        for (int j = 0; j < 48; j++)
          for (int i = 0; i < 60; i++) {
            const double a = Icon::of(k).solid(i, j, 2, 2, level);
            sum += a;
            assert(a >= 0 && a <= 1 && (a == 0 || i && j && i < 59 && j < 47));
          }
        assert(sum > last);
        last = sum;
      }
    }
  }
  { // Gauges: the background stays, what is drawn over it grows with the fuel, nothing is cut off.
    for (int style : {FuelBar, FuelTriangle, FuelDial}) {
      const Gauge g{style, 120, Gauge::tall(style, 60, 8) * 2, 2};
      double last = -1, first = 0;
      for (int step = 0; step <= Gauge::Steps; step++) {
        double sum = 0, side = 0, background = 0;
        for (int j = -2; j < g.h + 2; j++)
          for (int i = -2; i < 122; i++) {
            const double a = g.over(i + .5, j + .5, step);
            assert(a >= 0 && a <= 1 && (a == 0 || i >= -1 && i < 121 && j >= -1 && j < g.h + 1));
            sum += a, side += a * i, background += g.back(i + .5, j + .5);
          }
        assert(background > 100);
        const double now = style == FuelDial ? side / sum : sum; // the pointer goes right instead
        assert(step == 0 || now > last);
        last = now;
        if (!step)
          first = sum;
        if (style != FuelDial && step == Gauge::Steps / 2) // half a tank: half the bar, a quarter of the triangle
          assert(abs(sum / background - (style == FuelBar ? .5 : .25)) < .02);
        if (style != FuelDial && step == Gauge::Steps)
          assert(first == 0 && abs(sum - background) < .01);
      }
    }
  }
  // Menu: controller.
  file = "test-pad-" + to_string(GetCurrentProcessId()) + ".ini";
  {
    static bool typing = false;
    pad::keyboardBusy = [] { return typing; };
    using namespace pad;
    const uint32_t stickDown = 1 << 17;
    int kind = Xbox;
    uint32_t was = 0;
    bool parked = true;
    auto hold = [&](uint32_t b, double t = .02) { // through the real event path
      pad::receive(nullptr, {}, view(to_string(b | uint32_t(kind) << 20).c_str()));
      clockNow += t;
      poll(parked);
      was = b;
    };
    auto hit = [&](uint32_t b, uint32_t with = 0) {
      hold(with);
      hold(b | with);
      hold(with);
      hold(0);
    };
    auto chordFor = [&](uint32_t b, double t) {
      hold(0);
      hold(b);
      hold(b, t);
      hold(0);
    };
    clockNow = 100;
    hold(0);
    assert(family == Xbox && !menu && string(status) == "Controller connected");
    hit(A), hit(Down), hit(LS);
    assert(!menu);
    chordFor(LS | RS, .05);
    assert(!menu); // too short
    chordFor(LS | RS, .3);
    assert(menu && hints);
    setTab(General);
    focusRow = 0;
    hit(Down);
    assert(focusRow == 1);
    hit(stickDown);
    assert(focusRow == 2);
    parked = false;
    hit(stickDown);
    assert(focusRow == 2); // the stick is steering a moving car
    parked = true;
    focusOn("Enabled");
    hit(A);
    assert(!V(Enabled));
    hit(X);
    assert(V(Enabled));
    focusOn("fSpeedMultiplier");
    hit(Right);
    double one = V(fSpeedMultiplier);
    assert(one > 1);
    hit(X), hit(Right, RT);
    assert(V(fSpeedMultiplier) > one + .1);
    hit(X);
    hold(Right), hold(Right, .1);
    assert(V(fSpeedMultiplier) == one); // no repeat yet
    hold(Right, .35), hold(Right, .1);
    assert(V(fSpeedMultiplier) > one + .05);
    hold(0);
    hit(RB);
    assert(tab == Layout);
    hit(LB), hit(LB);
    assert(tab == Other);
    focusOn("UnitColor");
    hit(A);
    assert(picking >= 0);
    hit(RB); // must not type a hex digit
    assert(typed.empty());
    focusOn("UnitColor");
    hit(A), hit(Down), hit(B);
    assert(picking < 0 && menu);
    focusOn("ReloadKey");
    hit(A);
    assert(binding >= 0);
    hit(RB), hit(A);
    assert(binding >= 0);
    hit(X);
    assert(binding < 0 && V(ReloadKey) == 0);
    hit(Y), hit(Y);
    assert(V(ReloadKey) == 120 && V(fSpeedMultiplier) == 1); // tab reset
    V(Scale) = 2;
    hit(Y, LT);
    assert(V(Scale) == 2);
    hit(Y, LT);
    assert(V(Scale) == 1);
    // A pad press that comes with a key is the keyboard being shown as a pad.
    int row = focusRow;
    typing = true;
    hit(Down);
    typing = false;
    hold(Down), hold(Down, 1);
    assert(focusRow == row);
    hold(0, 1);
    hit(Down);
    assert(focusRow != row);
    hold(B);
    assert(!menu);
    hold(B, .5), hold(0);
    assert(!menu);
    // Other shortcuts; View + Start stays LarpMoreBetter's.
    V(PadMenu) = 3;
    chordFor(View | Start, 1);
    chordFor(LS | RS, 1);
    chordFor(View, .3);
    assert(!menu);
    chordFor(View, .8);
    assert(menu);
    chordFor(View, .8);
    assert(!menu);
    V(PadMenu) = 2;
    chordFor(LB | RB | Down, .3);
    assert(menu);
    hit(B);
    V(PadMenu) = 0;
    chordFor(LS | RS, 1), chordFor(View, 1);
    assert(!menu);
    kind = DualSense;
    hold(0);
    assert(string(name(A)) == "Cross" && string(name(LB)) == "L1");
    for (const char *junk : {"", "x", "-1", "nan", "1e30", "7340032"})
      pad::receive(nullptr, {}, view(junk));
    poll(true);
    assert(family == DualSense);
    pad::receive(nullptr, {}, view("0"));
    poll(true);
    assert(family == None && !hints && string(status) == "Controller disconnected");
    if (job.valid())
      job.wait();
    settle();
    status = "";
    cfg = {};
    dirty = false;
    fs::remove(file);
    setTab(General);
  }
  // Menu: keyboard.
  file = "test-menu-" + to_string(GetCurrentProcessId()) + ".ini";
  tap(117);
  assert(menu);
  focusOn("Enabled");
  tap(VK_RIGHT);
  assert(!V(Enabled));
  tap(VK_DELETE);
  assert(V(Enabled));
  focusOn("Anchor");
  tap(VK_RIGHT);
  tap(VK_RIGHT);
  assert(V(Anchor) == 0);
  tap(VK_LEFT);
  assert(V(Anchor) == 4);
  focusOn("Scale"); // percentages are typed as shown
  for (char c : string("150"))
    tap(c);
  tap(VK_RETURN);
  assert(V(Scale) == 1.5 && menu);
  focusOn("X");
  tap(VK_OEM_MINUS);
  tap('5');
  tap('0');
  tap(VK_DOWN); // leaving the row commits
  assert(V(X) == -50);
  // Settings that would do nothing are out of the way until they matter.
  auto listed = [](const char *name) {
    for (auto &r : rowsOf(tab))
      if (!r.header && string_view(r.m->name) == name)
        return true;
    return false;
  };
  focusOn("FadeStopped");
  assert(!listed("Delay"));
  tap(VK_RETURN);
  assert(V(FadeStopped) && listed("Delay"));
  tap(VK_RETURN);
  assert(!listed("Delay"));
  // Sections: one open at a time, and every setting can be reached.
  setTab(Text);
  openSection[Text] = -1;
  assert(rowsOf(Text).size() == 6);
  focusRow = 2;
  tap(VK_RETURN);
  assert(rowsOf(Text).size() == 12 && focusRow == 2 && listed("SpeedFont"));
  focusRow = 9; // the next header down
  assert(rowsOf(Text)[9].header);
  tap(VK_RIGHT);
  assert(!listed("SpeedFont") && listed("UnitFont") && rowsOf(Text)[focusRow].header && focusRow == 3);
  tap(VK_LEFT);
  assert(rowsOf(Text).size() == 6 && menu);
  {
    auto keep = cfg;
    for (const char *on : {"FadeStopped", "Backing", "Info", "Estimate", "Arrow", "FuelIcon", "FuelStyle", "GearNumber", "GearStick"})
      cfg.v[Config::index(on)] = 1;
    cfg.v[Config::index("Theme")] = 6;
    cfg.v[Config::index("ColorMove")] = ColorCycle;
    cfg.v[Config::index("LineShape")] = 8, cfg.v[Config::index("Streaks")] = cfg.v[Config::index("PatternMix")] = cfg.v[Config::index("Sparks")] = 1, cfg.v[Config::index("FlowBy")] = 4; // a pattern
    for (auto &m : meta) {
      cfg.v[Config::index("FuelStyle")] = string_view(m.name) == "DialLabel" ? 3 : 1; // its switch is another one
      cfg.v[Config::index("UnitAttach")] = string_view(m.name) == "UnitCorner" || string_view(m.name).substr(0, 7) == "UnitGap";
      cfg.v[Config::index("GearColorBy")] = string_view(m.needs) == "GearMany";
      focusOn(m.name);
      assert(string(rowsOf(tab)[focusRow].m->name) == m.name && !rowsOf(tab)[focusRow].header);
    }
    cfg = keep;
  }
  // The background's switch brings up its settings, with the elements in a list of their own.
  setTab(Layout);
  openSection[Layout] = -1;
  focusOn("Backing");
  assert(!listed("BackingReach"));
  tap(VK_RETURN);
  assert(V(Backing) && listed("BackingReach") && listed("BackingColor") && listed("BackingShade") && !listed("BackingFuel"));
  assert(string_view(rowsOf(tab)[focusRow].m->name) == "Backing" && !rowsOf(tab)[focusRow].header);
  assert(V(BackingColor) == 0 && V(BackingShade) == .65 && !V(BackingStyle) && listed("BackingStyle"));
  tap(VK_DOWN), tap(VK_DOWN), tap(VK_DOWN), tap(VK_DOWN); // its header, Style, Size, Elements
  assert(rowsOf(tab)[focusRow].header && string_view(rowsOf(tab)[focusRow].name()) == "Elements");
  tap(VK_RIGHT);
  assert(listed("BackingFuel") && listed("BackingArrow") && listed("BackingColor") && string_view(rowsOf(tab)[focusRow].name()) == "Elements");
  for (auto &m : meta)
    if (*m.inner)
      assert(cfg.v[Config::index(m.name)] == 1);
  tap(VK_DOWN), tap(VK_RETURN);
  assert(!V(BackingSpeed) && V(BackingUnit));
  tap(VK_RETURN), tap(VK_UP), tap(VK_LEFT);
  assert(V(BackingSpeed) && !listed("BackingFuel") && listed("BackingReach"));
  focusOn("Backing"), tap(VK_RETURN);
  assert(!V(Backing) && !listed("BackingReach"));
  // Everything that moves something is in the tab Position, in sections only. Attached, MPH
  // asks for a corner instead of a place; the first one asked for is the bottom right.
  for (auto &m : meta) {
    const string_view n = m.name;
    if (m.tab == Position)
      assert(*m.section);
    else
      assert(n.back() != 'X' && n.back() != 'Y' && n.substr(max<size_t>(n.size(), 4) - 4) != "Spot");
  }
  focusOn("UnitAttach");
  assert(tab == Position && !V(UnitAttach) && listed("UnitX") && listed("UnitY") && !listed("UnitCorner") && !listed("UnitGapX"));
  tap(VK_RETURN);
  assert(V(UnitAttach) && listed("UnitCorner") && listed("UnitGapX") && listed("UnitGapY") && !listed("UnitX") && !listed("UnitY"));
  focusOn("UnitCorner");
  assert(V(UnitCorner) == 3 && shown(*rowsOf(tab)[focusRow].m, 3) == "Bottom right");
  tap(VK_LEFT);
  assert(shown(*rowsOf(tab)[focusRow].m, V(UnitCorner)) == "Bottom left");
  auto says = [&](const char *section) {
    for (auto &r : rowsOf(Position))
      if (r.header && string_view(r.name()) == section)
        return placed(r);
    return string("none");
  };
  assert(says("MPH / KM/H") == "Attached" && says("Speed number") == "Not moved");
  focusOn("SpeedX"), tap(VK_RIGHT);
  assert(V(SpeedX) == 1 && says("Speed number") == "Moved");
  tap(VK_DELETE), focusOn("IconX"), tap(VK_LEFT);
  assert(says("Engine and fuel icons") == "Upper right, moved");
  tap(VK_DELETE), focusOn("UnitCorner");
  tap(VK_DELETE), focusOn("UnitAttach"), tap(VK_RETURN);
  assert(says("MPH / KM/H") == "Not moved");
  assert(!V(UnitAttach) && V(UnitCorner) == 3);
  // Every text has its own font, and falls back on the one for all.
  focusOn("SpeedFont");
  assert(listed("Stroke"));
  tap(VK_RETURN);
  assert(fontPage() && focusRow == 0);
  tap(VK_DOWN), tap(VK_DOWN), tap(VK_DOWN);
  assert(V(SpeedFont) == 3 && faceOf(Config::index("SpeedFont"), 3) == 2);
  tap('A'); // no hex typing here
  assert(typed.empty());
  tap(VK_ESCAPE);
  assert(menu && picking < 0 && string(rowsOf(tab)[focusRow].m->name) == "SpeedFont" && !listed("Stroke"));
  assert(V(Font) == 0 && V(UnitFont) == 0);
  focusOn("Font");
  tap(VK_RIGHT);
  assert(V(Font) == 1 && faceOf(Config::index("UnitFont"), 0) == 1 && faceOf(Config::index("SpeedFont"), V(SpeedFont)) == 2);
  tap(VK_DELETE);
  focusOn("SpeedFont");
  tap(VK_DELETE);
  assert(!V(Font) && !V(SpeedFont));
  focusOn("SpeedColor");
  tap(VK_RETURN);
  assert(picking >= 0);
  for (char c : string("12ABEF"))
    tap(c);
  assert(int(V(SpeedColor)) == 0x12abef);
  tap(VK_ESCAPE);
  assert(menu && picking < 0);
  for (int c : swatches) {
    double q[3]{};
    rgbToHsv(c, q);
    assert(hsvToRgb(q) == c);
  }
  focusOn("MenuKey");
  tap(VK_RETURN);
  tap(VK_F9 - 0); // taken by Reload
  assert(V(MenuKey) == 117 && binding >= 0);
  tap(VK_F7);
  assert(V(MenuKey) == VK_F7 && binding < 0);
  focusOn("ReloadKey");
  tap(VK_RETURN);
  tap(VK_DELETE);
  assert(V(ReloadKey) == 0);
  setTab(Layout);
  tap('R');
  assert(V(Scale) == 1.5); // asks first
  tap('R');
  assert(V(Scale) == 1 && V(MenuKey) == VK_F7);
  tap(VK_HOME);
  tap(VK_HOME);
  assert(V(MenuKey) == 117 && V(ReloadKey) == 120);
  tap(VK_ESCAPE);
  assert(!menu);
  clockNow += 1;
  settle();
  assert(!dirty);
  fs::remove(file);
  auto dll = LoadLibraryW(L"dist/plugins/Gaugeworks.asi");
  assert(dll);
  auto init = (vise_plugin_entry_fn)GetProcAddress(dll, "vise_plugin_init");
  auto shutdown =
      (vise_plugin_shutdown_fn)GetProcAddress(dll, "vise_plugin_shutdown");
  vise_host_api_v1 host{};
  host.size = offsetof(vise_host_api_v1, read_log);
  host.abi_major = 1;
  host.abi_minor = 6;
  host.subscribe_event = [](void *, vise_str_view_t name, vise_event_fn f,
                            void *, vise_handle_t *out) {
    if (string_view(name.data, name.len) == "speedometer.v1.car") {
      carFn = f;
      out->id = 5;
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.pad") {
      padFn = f;
      out->id = 7;
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.rpm") {
      revFn = f;
      out->id = 6;
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.electric") {
      *out = {14, 0};
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.status") {
      *out = {15, 0};
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.under") {
      *out = {13, 0};
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.cover") {
      coverFn = f;
      *out = {12, 0};
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.info") {
      out->id = 8;
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.craft") {
      *out = {16, 0};
      return VISE_OK;
    }
    if (string_view(name.data, name.len) == "speedometer.v1.vehicle") {
      *out = {15, 0};
      return VISE_OK;
    }
    assert(string_view(name.data, name.len) == "speedometer.v1.mps");
    stepFn = f;
    out->id = 1;
    return VISE_OK;
  };
  host.register_hud = [](void *, vise_hud_fn f, void *, vise_handle_t *out) {
    drawFn = f;
    out->id = 2;
    return VISE_OK;
  };
  host.register_key = [](void *, vise_key_fn f, void *, vise_handle_t *out) {
    pressFn = f;
    out->id = 3;
    return VISE_OK;
  };
  host.register_tick = [](void *, vise_tick_fn, void *, vise_handle_t *out) {
    out->id = 4;
    return VISE_OK;
  };
  host.unregister_tick = host.unsubscribe_event = host.unregister_hud =
      host.unregister_key = [](void *, vise_handle_t) {
        unloads++;
        return VISE_OK;
      };
  static string baseText;
  host.target_image = [](void *, vise_target_image_info_v1 *out) {
    assert(out->size == sizeof *out);
    out->base_address = 0x7FFC09320000;
    return VISE_OK;
  };
  host.emit_event = [](void *, vise_str_view_t name, vise_str_view_t text, auto...) {
    if (string_view(name.data, name.len) == "speedometer.v1.base")
      baseText.assign(text.data, text.len);
    return VISE_OK;
  };
  vise_plugin_info_v1 info{};
  assert(init && shutdown && init(&host, &info) == VISE_OK);
  vise_draw_api_v1 d{};
  d.size = offsetof(vise_draw_api_v1, draw_text_px);
  d.draw_rect = [](void *, float x, float y, float w, float h, float r, float g,
                   float b, float a, float q) {
    lines++;
    if (painting) { // the RPM line, pixel by pixel
      assert(x == floor(x) && y == floor(y) && w >= 1 && h >= 1);
      for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
          auto &p = pixels[{int(x) + i, int(y) + j}];
          assert(!p || !a); // no pixel twice
          p = max(p, a);
        }
    }
    if (svg.is_open())
      svg << "<rect x='" << x << "' y='" << y << "' width='" << w << "' height='"
          << h << "' rx='" << q << "' fill='rgb(" << int(255 * r) << ","
          << int(255 * g) << "," << int(255 * b) << ")' opacity='" << a << "'/>\n";
  };
  d.draw_rect_outline = [](void *, float x, float y, float w, float h, float r,
                           float g, float b, float a, float q, float t) {
    if (svg.is_open())
      svg << "<rect x='" << x << "' y='" << y << "' width='" << w << "' height='"
          << h << "' rx='" << q << "' fill='none' stroke-width='" << t
          << "' stroke='rgb(" << int(255 * r) << "," << int(255 * g) << ","
          << int(255 * b) << ")' opacity='" << a << "'/>\n";
  };
  d.draw_line = [](void *, float x, float y, float X, float Y, float r, float g,
                   float b, float a, float w) {
    lines++;
    assert(isfinite(x) && isfinite(y) && w > 0);
    if (svg.is_open())
      svg << "<path d='M" << x << " " << y << "L" << X << " " << Y
          << "' stroke='rgb(" << int(255 * r) << "," << int(255 * g) << ","
          << int(255 * b) << ")' opacity='" << a << "' stroke-width='" << w
          << "'/>\n";
  };
  d.measure_text = [](void *, vise_str_view_t v, float z, float *w, float *h) {
    *w = v.len * 8 * z;
    *h = z * 16;
  };
  d.draw_text = [](void *, float x, float y, vise_str_view_t v, float z, float,
                   float, float, float, int align) {
    if (svg.is_open())
      svg << "<text x='" << x << "' y='" << y + 16 * z
          << "' fill='white' font-size='" << z * 16 << "' text-anchor='"
          << (align ? "end" : "start") << "'>" << v.data << "</text>";
  };
  for (auto resolution : {pair{1920, 1080}, pair{1920, 1200}, pair{3440, 1440},
                          pair{5120, 1440}, pair{3840, 2160}}) {
    d.viewport_width = float(resolution.first);
    d.viewport_height = float(resolution.second);
    stepFn(nullptr, {}, view(driving ? "27.5" : "-1"));
    lines = 0;
    drawFn(nullptr, &d);
    assert(lines);
  }
  assert(baseText == "140720462757888");
  stepFn(nullptr, {}, view("0"));
  lines = 0;
  drawFn(nullptr, &d);
  assert(lines);
  stepFn(nullptr, {}, view("-2"));
  lines = 0;
  drawFn(nullptr, &d);
  assert(!lines);
  auto start = chrono::steady_clock::now();
  for (int i = 0; i < 100000; i++) {
    stepFn(nullptr, {}, view(driving ? "27.5" : "-1"));
    drawFn(nullptr, &d);
  }
  printf("Mock event + HUD %.4f us/frame\n",
         chrono::duration<double, micro>(chrono::steady_clock::now() - start)
                 .count() /
             100000);
  driving = false;
  stepFn(nullptr, {}, view(driving ? "27.5" : "-1"));
  lines = 0;
  drawFn(nullptr, &d);
  assert(!lines);
  pressFn(nullptr, 117, 1, 0);
  drawFn(nullptr, &d);
  assert(lines);
  pressFn(nullptr, 27, 1, 0);
  drawFn(nullptr, &d);
  for (int i = 0; i < 8; i++) { // let the panel slide away
    Sleep(120);
    drawFn(nullptr, &d);
  }
  lines = 0;
  drawFn(nullptr, &d);
  assert(!lines);
  // Live revs draw the bar; no revs, or leaving the car, takes it away.
  auto drawn = [&](const char *rpm, const char *mps) {
    revFn(nullptr, {}, view(rpm));
    stepFn(nullptr, {}, view(mps));
    for (int i = 0; i < 4; i++) { // the bar eases toward its value
      drawFn(nullptr, &d);
      Sleep(60);
    }
    lines = 0;
    drawFn(nullptr, &d);
    return lines;
  };
  int bare = drawn("-1", "20"), low = drawn("90006500", "20"),
      high = drawn("640006500", "20");
  printf("Lines: no revs %d, idle %d, redline %d\n", bare, low, high);
  assert(bare && low > bare && high > low + 10);
  assert(drawn("junk", "20") >= low && drawn("-1", "20") == bare);
  assert(drawn("640006500", "-1") == 0);
  // The RPM line has no break or thin spot in any shape, softness, size or place.
  painting = true;
  int cases = 0;
  static Rumble cycle;
  cycle.level = 1;
  for (int shape = 0; shape < FirstPattern; shape++)
    for (double soft : {1., 6., 20.})
      for (double bump : {0., 7., 14.})
        for (double z : {.67, 1., 2.})
          for (double at : {0., .37}) {
            Curve c{shape, 214, 20, soft, bump, .9, 2.1, shape == EngineRumble ? &cycle : nullptr};
            pixels.clear();
            const double thick = 3.5;
            Ribbon{&d, 100 + at, 200 + at, z, 1}.paint(c, 0, c.total(), thick,
                                                      [](double) { return pair<Tint, double>(0xffffff, 1); });
            map<int, pair<double, double>> column; // paint in it, and its middle
            for (auto &[p, a] : pixels)
              column[p.first].first += a, column[p.first].second += a * (p.second + .5);
            int x0 = int(ceil(100 + at + thick * z)), x1 = int(100 + at + (c.total() - thick) * z);
            double before = NAN;
            for (int x = x0; x < x1; x++) {
              assert(column.count(x));
              double u = (x + .5 - 100 - at) / z, s = c.slope(u), full = thick * z * sqrt(1 + s * s);
              auto [sum, moment] = column[x];
              assert(abs(sum - full) < .06 * full + .05);
              double middle = moment / sum;
              assert(abs(middle - (200 + at - c.up(u) * z)) < .25);
              assert(isnan(before) || abs(middle - before) < 1 + abs(s) + .3);
              before = middle;
              assert(c.up(u) >= 0);
            }
            cases++;
          }
  // The patterns, at the ends of their settings: whole, on or above the base, never too steep.
  for (int kind = 0; kind < PatternCount; kind++)
    for (double length : {16., 40., 160.})
      for (double sharp : {0., 1.})
        for (double lean : {-1., 0., 1.})
          for (double second : {0., .5}) {
            const double z = length == 16 ? 2 : 1;
            const Pattern &p = Pattern::of({kind, length, sharp, lean, second, .3, .15, 14});
            assert(p.height > .5 && p.height <= 14 && p.height * p.steep() < Pattern::Steepest + .01);
            Curve c{FirstPattern + kind, 214, 20, 6, 14, 1, 33.3};
            c.pattern = &p;
            pixels.clear();
            Ribbon{&d, 100, 200, z, 1}.paint(c, 0, c.total(), 3.5, [](double) { return pair<Tint, double>(0xffffff, 1); });
            map<int, double> column;
            for (auto &[at, a] : pixels)
              column[at.first] += a;
            for (int x = int(100 + 4 * z); x < int(100 + (c.total() - 4) * z); x++) {
              const double u = (x + .5 - 100) / z;
              double full = 0; // over the pixel, as sharp crests turn within one
              for (int k = 0; k < 4; k++)
                full += 3.5 * z * sqrt(1 + pow(c.slope(u + (k - 1.5) / 4 / z), 2)) / 4;
              assert(column.count(x) && abs(column[x] - full) < .06 * full + .1); // no gap, no blot
              assert(c.up(u) >= 0 && c.up(u) < 14 + 25);
            }
            cases++;
          }
  painting = false;
  printf("Line unbroken in %d cases\n", cases);
  shutdown(&host);
  assert(unloads == 14 && coverFn && padFn && carFn && revFn);
  FreeLibrary(dll);
  svg.open("preview.svg");
  svg << "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 320 155'><rect "
         "width='320' height='155' fill='#191827'/>";
  s.norm = .978;
  s.rpm = 6570;
  s.reverse = false;
  s.speed = 56;
  Canvas{&d, 0, 0, 1, 1}.paint(s, motion.update(s, .01));
  svg << "</svg>";
  svg.close();

  // Menu screens, drawn with every ABI 1.10 call, then once without them.
  d.size = sizeof d;
  d.draw_text_px = [](void *, float x, float y, vise_str_view_t v, float z,
                      int32_t weight, float r, float g, float b, float a, int32_t align) {
    if (svg.is_open())
      svg << "<text x='" << x << "' y='" << y + z * .85 << "' font-size='" << z
          << "' font-family='Segoe UI' font-weight='" << (weight ? 600 : 400)
          << "' fill='rgb(" << int(255 * r) << "," << int(255 * g) << ","
          << int(255 * b) << ")' opacity='" << a << "' text-anchor='"
          << (align == 2 ? "end" : align ? "middle" : "start") << "'>"
          << esc(string(v.data, v.len)) << "</text>\n";
  };
  d.measure_text_px = [](void *, vise_str_view_t v, float z, int32_t weight,
                         float *w, float *h) {
    *w = float(gdiWidth({v.data, v.len}, z, weight));
    *h = z;
  };
  static int ids = 0, clips = 0;
  d.draw_rect_gradient = [](void *, float x, float y, float w, float h, float r,
                            float g, float b, float a, float R, float G, float B,
                            float, int32_t) {
    if (!svg.is_open())
      return;
    ids++;
    svg << "<linearGradient id='g" << ids << "'><stop stop-color='rgb("
        << int(255 * r) << "," << int(255 * g) << "," << int(255 * b)
        << ")'/><stop offset='1' stop-color='rgb(" << int(255 * R) << ","
        << int(255 * G) << "," << int(255 * B) << ")'/></linearGradient><rect x='"
        << x << "' y='" << y << "' width='" << w << "' height='" << h
        << "' fill='url(#g" << ids << ")' opacity='" << a << "'/>\n";
  };
  d.push_clip_rect = [](void *, float x, float y, float w, float h) {
    clips++;
    ids++;
    if (svg.is_open())
      svg << "<clipPath id='g" << ids << "'><rect x='" << x << "' y='" << y
          << "' width='" << w << "' height='" << h << "'/></clipPath><g clip-path='url(#g"
          << ids << ")'>\n";
  };
  d.pop_clip_rect = [](void *) {
    clips--;
    if (svg.is_open())
      svg << "</g>\n";
  };
  static map<uint32_t, tuple<int, int, vector<uint8_t>>> canvases;
  d.create_canvas = [](void *, uint32_t w, uint32_t h) {
    static uint32_t next = 1;
    if (canvases.size() >= 16) // as VISE does, for all mods together
      return 0u;
    canvases[next] = {int(w), int(h), {}};
    return next++;
  };
  d.update_canvas = [](void *, uint32_t id, const uint8_t *p, size_t n, uint32_t) {
    if (!canvases.count(id))
      return 0;
    get<2>(canvases[id]).assign(p, p + n);
    return 1;
  };
  d.destroy_canvas = [](void *, uint32_t id) { canvases.erase(id); };
  d.draw_canvas = [](void *, uint32_t id, float x, float y, float w, float h, float r,
                     float g, float b, float a) {
    if (!canvases.count(id))
      return 0;
    if (!svg.is_open())
      return 1;
    auto &[cw, ch, px] = canvases[id];
    auto tinted = px;
    for (size_t i = 0; i < px.size(); i += 4) {
      tinted[i] = uint8_t(px[i + 2] * b);
      tinted[i + 1] = uint8_t(px[i + 1] * g);
      tinted[i + 2] = uint8_t(px[i] * r);
    }
    BITMAPFILEHEADER f{0x4d42};
    BITMAPV5HEADER v{sizeof v, cw, -ch, 1, 32, BI_BITFIELDS};
    v.bV5RedMask = 0xff0000, v.bV5GreenMask = 0xff00, v.bV5BlueMask = 0xff;
    v.bV5AlphaMask = 0xff000000, v.bV5CSType = LCS_sRGB;
    f.bfOffBits = sizeof f + sizeof v;
    f.bfSize = DWORD(f.bfOffBits + tinted.size());
    string raw((char *)&f, sizeof f);
    raw.append((char *)&v, sizeof v).append((char *)tinted.data(), tinted.size());
    static const char *abc = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    svg << "<image x='" << x << "' y='" << y << "' width='" << w << "' height='" << h
        << "' opacity='" << a << "' href='data:image/bmp;base64,";
    for (size_t i = 0; i < raw.size(); i += 3) {
      uint32_t q = 0;
      for (int j = 0; j < 3; j++)
        q = q << 8 | (i + j < raw.size() ? uint8_t(raw[i + j]) : 0);
      for (int j = 0; j < 4; j++)
        svg << (i + j > raw.size() ? '=' : abc[q >> (18 - 6 * j) & 63]);
    }
    svg << "'/>\n";
    return 1;
  };
  file = "test-shots-" + to_string(GetCurrentProcessId()) + ".ini";
  mouseSource = [](const vise_draw_api_v1 *, double, double, double) { return fakeMouse; };
  cfg = {};
  auto shoot = [&](const char *name, float w, float h) {
    d.viewport_width = w;
    d.viewport_height = h;
    for (int i = 0; i < 8; i++) {
      hud(nullptr, &d);
      Sleep(60);
    }
    if (!name)
      return;
    svg.open(name);
    svg << "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 " << w << " " << h
        << "'><rect width='100%' height='100%' fill='#5d7480'/>\n";
    hud(nullptr, &d);
    svg << "</svg>";
    svg.close();
    assert(!clips);
  };
  fs::create_directories("shots");
  openMenu(true);
  if (part != 'm') {
  setTab(General);
  shoot("shots/general.svg", 1920, 1080);
  setTab(Layout);
  shoot("shots/position.svg", 2560, 1440);
  assert(canvases.size() == 2 && !unitLabel.broken); // rebuilt, old one freed; and one for all icons
  assert(Label::fit("MPH", gdiWidth("MPH", 60, 0), 60) > 75); // host sizes by em
  assert(abs(Label::fit("MPH", gdiWidth("MPH", 60, 0) / 1.33, 60) - 60) < 1.5); // by line
  setTab(Text);
  openSection[Text] = -1;
  V(SpeedFont) = 2, V(UnitFont) = 5, V(RpmFont) = 8, V(InfoFont) = 4, V(Info) = 1, V(ContextSize) = 16;
  shoot("shots/style.svg", 1920, 1080);
  focusOn("UnitFont");
  shoot("shots/section.svg", 1920, 1080);
  tap(VK_RETURN);
  shoot("shots/fonts.svg", 1920, 1080);
  tap(VK_ESCAPE);
  V(SpeedFont) = V(UnitFont) = V(RpmFont) = V(InfoFont) = V(Info) = 0;
  focusOn("UnitColor");
  tap(VK_RETURN);
  shoot("shots/color.svg", 1920, 1080);
  tap(VK_ESCAPE);
  pad::receive(nullptr, {}, view("1048576"));
  pad::poll(true);
  pad::hints = true;
  focusOn("PadMenu");
  shoot("shots/pad.svg", 1920, 1080);
  pad::receive(nullptr, {}, view("2097152"));
  pad::poll(true);
  pad::hints = true;
  focusOn("Scale");
  shoot("shots/pad-ps.svg", 1920, 1080);
  pad::receive(nullptr, {}, view("0"));
  pad::poll(true);
  status = "";
  focusOn("RpmSize");
  shoot("shots/rpm.svg", 1920, 1080);
  focusOn("ColorWild");
  assert(focusRow < int(rowsOf(tab).size()) && string_view(rowsOf(tab)[focusRow].m->name) != "ColorWild"); // hidden while off
  {
    auto keep = cfg;
    cfg.v[Config::index("ColorMove")] = RainbowRoad;
    cfg.v[Config::index("Thickness")] = 6;
    focusOn("ColorMove");
    shoot("shots/moving.svg", 1920, 1080);
    cfg = keep;
  }
  // With the menu open the speedometer stays, whatever hides it otherwise: here a parked car
  // with its engine on. Counted: what is drawn below the menu's right edge.
  {
    static int seen;
    static float edge;
    auto keep = cfg;
    vise_draw_api_v1 e = d;
    e.draw_rect = [](void *, float x, float, float, float, float, float, float, float a, float) { seen += x > edge && a > .01f; };
    e.draw_line = [](void *, float x, float, float, float, float, float, float, float a, float) { seen += x > edge && a > .01f; };
    edge = 1000;
    cfg.v[Config::index("FadeStopped")] = 1, cfg.v[Config::index("Delay")] = 0, cfg.v[Config::index("Duration")] = .05;
    for (int t = 0; t < TabCount; t++) {
      setTab(t);
      for (int i = 0; i < 12; i++) {
        receive(nullptr, {}, view("0")), receiveRevs(nullptr, {}, view("90006800"));
        seen = 0;
        hud(nullptr, &e);
        Sleep(12);
      }
      assert(seen);
    }
    // In the tab RPM line a standing car's line goes up and down by itself; a moving car's is its own.
    setTab(RpmBar);
    for (const char *mps : {"0", "1.5", "20"}) { // 1.5: rolling a little is still standing
      double low = 1, high = 0;
      for (int i = 0; i < 260; i++) {
        receive(nullptr, {}, view(mps)), receiveRevs(nullptr, {}, view("90006800"));
        hud(nullptr, &e);
        if (i > 20)
          low = min(low, motion.bar), high = max(high, motion.bar);
        Sleep(12);
      }
      assert(atof(mps) < 2 ? low < .1 && high > .9 : high < .2 && low > .1);
    }
    setTab(Text);
    // Move Y moves the animation by just that much, and nothing else.
    {
      static vector<array<float, 4>> put, line;
      static map<uint32_t, int> sizes;
      static uint32_t next;
      vise_draw_api_v1 p = d;
      p.create_canvas = [](void *, uint32_t w, uint32_t h) { return sizes[++next] = int(w * h), next; };
      p.update_canvas = [](void *, uint32_t id, const uint8_t *, size_t, uint32_t) -> int32_t { return sizes.count(id) ? 1 : 0; };
      p.destroy_canvas = [](void *, uint32_t id) { sizes.erase(id); };
      p.draw_canvas = [](void *, uint32_t id, float x, float y, float w, float h, float, float, float, float) -> int32_t {
        if (!sizes.count(id))
          return 0;
        if (id == show.id)
          put.push_back({x, y, w, h});
        return 1;
      };
      p.draw_rect = [](void *, float x, float y, float w, float h, float, float, float, float, float) { line.push_back({x, y, w, h}); };
      const auto own = cfg;
      const Motion before = motion;
      swap(show.id, next), show.id = 0, show.alone = true, show.again = {}, show.wait = 1, show.state = Show::Idle;
      cfg.v[Config::index("ColorMove")] = Aurora, cfg.v[Config::index("ColorWild")] = 1, cfg.v[Config::index("Beneath")] = 0;
      array<float, 4> at[3];
      vector<array<float, 4>> lines[3];
      for (int n = 0; n < 3; n++) {
        cfg.v[Config::index("ColorY")] = n == 0 ? 0 : n == 1 ? -40 : 25;
        motion = before;
        Sample s;
        s.id = 1, s.speed = 20, s.rpm = 5000, s.limit = 6500, s.norm = .77, s.running = 1;
        for (int i = 0; i < 3; i++) {
          put.clear(), line.clear();
          const double f = motion.update(s, .02);
          Canvas{&p, 300, 300, 2, 1}.paint(s, f);
        }
        assert(put.size() == 1), at[n] = put[0], lines[n] = line;
      }
      assert(abs(at[1][1] - at[0][1] + 80) < .01 && abs(at[2][1] - at[0][1] - 50) < .01 && at[1][0] == at[0][0] && at[1][3] == at[0][3]);
      assert(lines[0] == lines[1] && lines[0] == lines[2]);
      show.close(&p), show.alone = false, show.dots.clear(), cfg = own, motion = before;
    }
    // Its key hides it, says so, and brings it back; a menu opened again always shows it.
    auto count = [&] {
      seen = 0;
      receive(nullptr, {}, view("0")), receiveRevs(nullptr, {}, view("90006800"));
      hud(nullptr, &e);
      return seen;
    };
    assert(count());
    tap('P');
    assert(!preview && !count());
    tap('P');
    assert(preview && count());
    tap('P'), openMenu(false), openMenu(true);
    assert(preview && count());
    focusOn("PreviewKey");
    tap(VK_RETURN), tap('Q');
    assert(binding >= 0 && V(PreviewKey) == 'P'); // means something here already
    tap(int(V(MenuKey)));
    assert(binding >= 0 && V(PreviewKey) == 'P');
    tap('H');
    assert(binding < 0 && V(PreviewKey) == 'H');
    tap('P');
    assert(preview);
    tap('H');
    assert(!preview);
    tap('H'), pad::act(pad::A, pad::A | pad::LT, false);
    assert(!preview);
    pad::act(pad::A, pad::A | pad::LT, false);
    assert(preview && menu), status = "";
    cfg = keep;
    setTab(Text);
  }
  receive(nullptr, {}, view("40"));
  receiveRevs(nullptr, {}, view("480006800"));
  assert(revs == 4800 && redline == 6800);
  // Info line: JSON text in, the chosen name out.
  receiveNames(nullptr, {}, view("\"Ocean Dr\\nVice-Dale County\\nVapid\\nVapid Dominator GT\\n\\u00dcber \\\"X\\\"\""));
  assert(names[0] == "Ocean Dr" && names[1] == "Vice-Dale County" && names[2] == "Vapid" &&
         names[3] == "Vapid Dominator GT" && names[4] == "\xC3\x9C" "ber \"X\"");
  for (const char *bad : {"", "\"", "12", "\"a\\nb\"", "\"\\u00\"", "\"a\\nb\\nc\\nd\\ne\\nf\""})
    receiveNames(nullptr, {}, view(bad));
  assert(names[0] == "Ocean Dr" && names[4] == "\xC3\x9C" "ber \"X\"");
  size_t infoIndex = 0;
  while (string(schema[infoIndex].name) != "Info") ++infoIndex;
  double oldInfo = cfg.v[infoIndex];
  cfg.v[infoIndex] = 4;
  shoot("shots/live.svg", 1920, 1080);
  {
    ifstream f("shots/live.svg");
    string svg((istreambuf_iterator<char>(f)), {});
    assert(svg.find("Vapid Dominator GT") != string::npos);
  }
  cfg.v[infoIndex] = oldInfo;
  receive(nullptr, {}, view("-1"));
  receiveRevs(nullptr, {}, view("-1"));
  assert(isnan(revs));
  // The open menu keeps the pad from the game; a PlayStation pad's own buttons steer it.
  {
    auto s = guard::shared();
    hud(nullptr, &d);
    assert(menu && s->until > LONGLONG(GetTickCount64()));
    setTab(General);
    s->at = LONGLONG(GetTickCount64()), s->family = 2, s->down = 0;
    hud(nullptr, &d);
    int before = focusRow;
    s->down = guard::gDown, s->presses[1]++;
    s->at = LONGLONG(GetTickCount64());
    hud(nullptr, &d);
    assert(focusRow == before + 1 && pad::heldNow == guard::gDown);
    s->down = 0;
    s->presses[5]++; // circle closes, and the hold ends with the menu
    s->at = LONGLONG(GetTickCount64());
    hud(nullptr, &d);
    assert(!menu && s->until < LONGLONG(GetTickCount64()));
    s->at = 0;
    openMenu(true);
    settle();
  }
  // Beneath the game's interface.
  {
    auto keep = cfg;
    openMenu(false);
    settle();
    d.viewport_width = 3840, d.viewport_height = 2160;
    auto set = [&](const char *n, double v) { cfg.v[Config::index(n)] = v; };
    auto step = [&](const char *mps = "30", const char *rpm = "655006800") {
      receive(nullptr, {}, view(mps));
      receiveRevs(nullptr, {}, view(rpm));
      receiveStatus(nullptr, {}, view("\"0.500 0.600 1\""));
      receiveNames(nullptr, {}, view("\"Velo Fino Dr\\nVice-Dale County\\nKarin\\n'98 Feroci\\nFeroci\""));
      lines = 0;
      hud(nullptr, &d);
      takePages();
      return lines;
    };
    auto until = [&] { // frames until the overlay rests
      int n = 0;
      while (step() && n < 200)
        n++;
      return n;
    };
    for (int i = 0; i < 12; i++) // the menu fades out
      step(), Sleep(40);
    receiveUnder(nullptr, {}, view("0"));
    sheet.reset(), lowerType.items.clear(), gamePages.clear();
    set("Anchor", 3), set("Scale", 1.15), set("Info", 1);
    V(Beneath) = 0;
    receiveUnder(nullptr, {}, view("1"));
    assert(step() && step());
    V(Beneath) = 1;
    int n = until();
    printf("Beneath after %d frames, %zu pages, %u pieces\n", n, sheet.pages.size(), board.frames[board.latest % 4].count);
    assert(n > 5 && n < 60);
    // Every font and line shape stays within what the game shows.
    size_t most = 0;
    for (int font = 0; font < faceCount; font++)
      for (int shape = 0; shape <= int(schema[Config::index("LineShape")].hi); shape++) {
        set("Streaks", shape % 2), set("PatternGrow", 0);
        set("Font", font), set("LineShape", shape), set("BumpHeight", 12), set("FuelStyle", font % 4);
        const int took = until();
        if (took >= 80)
          printf("Beneath: font %d shape %d does not fit\n", font, shape), fflush(stdout);
        assert(took < 80);
        most = max<size_t>(most, board.frames[board.latest % 4].count);
        assert(!step() && !sheet.full);
      }
    printf("Beneath: at most %zu pieces\n", most);
    cfg = keep;
    V(Beneath) = 1;
    // The user's own look, for the eye.
    set("Anchor", 3), set("Scale", 1.15), set("Y", 220), set("MarginX", 35), set("MarginY", 0), set("LineShape", 4), set("Softness", 1);
    set("BumpHeight", 2), set("Width", 250), set("Incline", 15.284), set("Thickness", 7.5), set("Italic", 1), set("Tracking", 6);
    set("UnitX", 207), set("UnitY", 44), set("UnitSize", 32), set("RpmSize", 16), set("ContextSize", 20), set("Theme", 6), set("Info", 1), set("Arrow", 1);
    until();
    for (int i = 0; i < 40; i++)
      step("30");
    int font = 0;
    for (const char *name : {"original", "script", "comic"}) {
      set("Font", font++ ? font == 2 ? 1 : 3 : 0);
      until();
      assert(board.frames[board.latest % 4].count);
      auto frame = gameFrame(3840, 2160, .25);
      bmp((string("shots/under-") + name + ".bmp").c_str(), frame, 3840, 3100, 1800, 740, 360);
      V(Beneath) = 0;
      svg.open(string("shots/over-") + name + ".svg");
      svg << "<svg xmlns='http://www.w3.org/2000/svg' width='740' height='360' viewBox='3100 1800 740 360'><rect x='3100' y='1800' width='740' height='360' fill='#404040'/>";
      step("30");
      svg << "</svg>";
      svg.close();
      V(Beneath) = 1;
      until();
    }
    set("Font", 0);
    until();
    // The script stops answering: the overlay is back within a quarter second.
    Sleep(300);
    receive(nullptr, {}, view("30"));
    lines = 0;
    hud(nullptr, &d);
    assert(lines);
    assert(until() < 5);
    openMenu(true); // settings show the overlay, and nothing beneath
    assert(step() && !board.frames[board.latest % 4].count);
    openMenu(false);
    for (int i = 0; i < 12; i++)
      step(), Sleep(40);
    until();
    step("-1"); // out of the car
    assert(!board.frames[board.latest % 4].count);
    for (const char *bad : {"", "x", "-", "99999999999999999999 1", "4294967295"})
      receiveUnder(nullptr, {}, view(bad));
    sheet.ready.clear(), sheet.drawn = 0;
    // Many sizes in a row: pages are reused, not piled up.
    for (int i = 0; i < 14; i++) {
      set("Scale", .8 + i * .05);
      until();
    }
    assert(sheet.pages.size() <= 10);
    set("Scale", 1.15);
    until();
    string have;
    for (auto &p : gamePages)
      have += " " + to_string(p.first);
    lines = 0;
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < 200; i++)
      receive(nullptr, {}, view("30")), hud(nullptr, &d), receiveUnder(nullptr, {}, view((to_string(board.latest) + have).c_str()));
    assert(!lines);
    printf("Beneath: %.0f us a frame\n", chrono::duration<double, micro>(chrono::steady_clock::now() - start).count() / 200);
    sheet.drawn = 0;
    cfg = keep;
    receive(nullptr, {}, view("-1"));
    settle();
  }
  if (!part)
    testPosition(63), testGear(), testCraft();
  // The phone clears the speedometer away and gives it back.
  {
    auto keep = cfg;
    openMenu(false);
    settle();
    d.viewport_width = 1920, d.viewport_height = 1080;
    cfg.v[Config::index("Anchor")] = 3;
    auto after = [&](const char *cover, double seconds) { // lines drawn after a while of it
      for (double t = 0; t < seconds; t += .05) {
        receive(nullptr, {}, view("30"));
        if (cover)
          receiveCover(nullptr, {}, view(cover));
        hud(nullptr, &d);
        Sleep(50);
      }
      lines = 0;
      receive(nullptr, {}, view("30"));
      hud(nullptr, &d);
      return lines;
    };
    const char *phone = "\"0.7500 0.4000 0.2000 0.5500\"", *away = "\"0.0100 0.0100 0.2000 0.2000\"";
    int normal = after("\"0\"", 1);
    assert(normal);
    assert(!after(phone, .2));          // gone within a fifth of a second
    assert(!after("\"0\"", .1));        // no blinking when it closes
    assert(after("\"0\"", .7) == normal);
    assert(after(away, .3) == normal);  // elsewhere on the screen
    cfg.v[Config::index("MakeRoom")] = 2;
    assert(!after(away, .3));
    assert(!after("\"0 0 0 0 1\"", .3));
    cfg.v[Config::index("MakeRoom")] = 1;
    assert(!after("\"0 0 0 0 1\"", .3)); // a message, place unknown
    ui::working = true;
    assert(after("\"0 0 0 0 1\"", .7) == normal); // known, and not here
    assert(!after("\"0.7500 0.4000 0.2000 0.5500 1\"", .3)); // with the phone up as well
    ui::working = false;
    cfg.v[Config::index("MakeRoom")] = 0;
    assert(after(phone, .7) == normal);
    cfg.v[Config::index("MakeRoom")] = 1;
    assert(!after(phone, .3));
    assert(after(nullptr, 1.9) == normal); // the script stopped: it comes back by itself
    for (const char *bad : {"", "\"", "\"nan 0 1 1\"", "\"0 0 -1 1\"", "junk", "\"1 2\""}) {
      receiveCover(nullptr, {}, view(bad));
      assert(after(nullptr, .1) == normal);
    }
    receiveCover(nullptr, {}, view(phone));
    openMenu(true); // settings always show the speedometer
    receiveCover(nullptr, {}, view(phone));
    assert(after(phone, .3) >= normal);
    cfg = keep;
    receiveCover(nullptr, {}, view("0"));
    receive(nullptr, {}, view("-1"));
    settle();
  }
  // Reading the game's interface, against a small copy of its layout.
  {
    auto mem = (uint8_t *)VirtualAlloc(nullptr, 0xA000000, MEM_RESERVE, PAGE_READWRITE);
    auto heap = (uint8_t *)VirtualAlloc(nullptr, 0x200000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    assert(mem && heap);
    uint64_t base = (uint64_t)mem;
    auto commit = [&](uint32_t at) { assert(VirtualAlloc(mem + (at & ~0xFFFu), 0x2000, MEM_COMMIT, PAGE_READWRITE)); };
    auto put = [](uint8_t *at, auto v) { memcpy(at, &v, sizeof v); };
    vector<ui::Item> found;
    ui::ready = -1;
    assert(!ui::showing(base, found) && ui::ready == 0); // unreadable: off
    for (auto &c : ui::CODE) {
      commit(c.at);
      for (int i = 0; c.hex[i * 2]; ++i)
        mem[c.at + i] = (uint8_t)stoi(string(c.hex + i * 2, 2), nullptr, 16);
    }
    commit(ui::OBJECT);
    ui::ready = -1;
    assert(!ui::showing(base, found) && ui::ready == 1); // no interface yet
    uint8_t *top = heap, *scenes = top + ui::SCENES, *slots = heap + 0x8000, *one = heap + 0x9000, *list = heap + 0x1F0000, *marks = heap + 0x1E0000;
    put(mem + ui::OBJECT, (uint64_t)top);
    put(scenes + 0x1C, 2u), put(scenes + 0x20, (uint64_t)slots), put(slots + 8, (uint64_t)one); // the first slot is empty
    put(one + 0x12E4, 5u), put(one + 0x12E8, (uint64_t)list), put(one + 0x12F8, (uint64_t)marks);
    auto make = [&](int i, int parent, float x, float y, float w, float h, uint32_t kind) {
      uint8_t *e = heap + 0x10000 + i * 0x400;
      put(e, base + kind), put(e + 0x70, parent < 0 ? 0 : (uint64_t)(heap + 0x10000 + parent * 0x400));
      put(e + 0x118, w), put(e + 0x11C, h), put(e + 0x120, x), put(e + 0x124, y), e[0x155] = 1, e[0x157] = 100;
      put(list + i * 8, (uint64_t)e);
      return e;
    };
    make(0, -1, 0, 0, 3840, 2160, 0x6310470);
    auto panel = make(1, 0, 1500, 800, 300, 100, 0x6310470);
    auto title = make(2, 1, 1510, 810, 200, 40, ui::TEXT_A);
    put(title + 0x198, 0x1234u);
    make(3, 0, 5, 5, 10, 10, 0x100); // not an element
    put(list + 32, (uint64_t)0x10);  // nor is this
    assert(ui::showing(base, found) == 3);
    assert(found[2].text == 0x1234 && found[2].x == 1510 && found[2].rw == 3840 && found[2].scene == 1);
    panel[0x155] = 0;
    assert(ui::showing(base, found) == 1); // hidden with what it sits in
    panel[0x155] = 1, marks[2] = 4;
    assert(ui::showing(base, found) == 2); // on its way out
    marks[2] = 0, panel[0x157] = 0;
    assert(ui::showing(base, found) == 1); // fully see-through
    panel[0x157] = 100;
    put(panel + 0x70, (uint64_t)panel);
    assert(ui::showing(base, found) == 1); // a loop ends
    put(panel + 0x70, (uint64_t)(heap + 0x10000));
    put(one + 0x12E4, 0xFFFFFFFFu);
    assert(ui::showing(base, found) >= 3); // a wild count
    put(one + 0x12E4, 1800u);
    for (int i = 3; i < 1800; ++i)
      make(i, 1, 1500, 800, 20, 20, 0x6310470);
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < 100; ++i)
      ui::showing(base, found);
    printf("Interface: %zu elements in %.0f us\n", found.size(), chrono::duration<double, micro>(chrono::steady_clock::now() - start).count() / 100);
    // Your speedometer's place at 4K, and what the game really put near it.
    const ui::Area area{.820, .846, 1, .984};
    auto only = [&](float x, float y, float w, float h, uint32_t kind) {
      make(1, 0, 2912, 1151, 864, 953, 0x6310470); // the empty corner it sits in
      make(2, 1, x, y, w, h, kind);
      put(one + 0x12E4, 3u);
    };
    double at = 100;
    ui::Watch watch;
    auto covers = [&] { return watch.covers(base, area, at += .1); };
    put(one + 0x12E4, 2u);
    ui::ready = -1, ui::working = false;
    assert(!covers() && ui::working);
    only(3015, 1849, 753, 255, 0x619DBA0); // the notice
    assert(covers());
    only(3456, 1814, 233, 104, ui::TEXT_A); // a button prompt
    assert(covers());
    // Drawn beneath: only what has nothing solid behind it counts.
    auto shows = [&] { return watch.covers(base, area, at += .1, true); };
    only(3456, 1814, 233, 104, ui::TEXT_A);
    assert(shows());
    make(3, 1, 3400, 1800, 400, 130, 0x61A0F90); // a box behind it
    put(one + 0x12E4, 4u);
    assert(!shows() && covers());
    make(3, 1, 3100, 1800, 200, 130, 0x61A0F90); // a box beside it
    assert(shows());
    only(3015, 1849, 753, 255, 0x619DBA0);
    assert(!shows());
    only(64, 1672, 604, 80, 0x61A0F90); // by the map
    assert(!covers());
    only(3676, 820, 112, 73, ui::TEXT_A); // above it
    assert(!covers());
    only(3015, 1849, 753, 255, 0x63100A0); // holds others, draws nothing
    assert(!covers());
    only(0, 0, 3840, 2160, 0x619DBA0); // the whole screen
    assert(!covers());
    only(3015, 1849, 753, 255, 0x619DBA0);
    auto root = heap + 0x10000;
    put(root + 0x118, 512.f), put(root + 0x11C, 1024.f); // on the phone's own screen
    assert(!covers());
    put(root + 0x118, 3840.f), put(root + 0x11C, 2160.f);
    assert(covers());
    at += 61;
    assert(!covers()); // it lives there
    title[0x155] = 0;
    assert(!covers());
    title[0x155] = 1;
    assert(covers()); // new again
    put(mem + ui::OBJECT, (uint64_t)0x10);
    assert(!covers()); // nothing readable: the speedometer stays
    ui::working = false;
    ui::ready = -1;
    VirtualFree(mem, 0, MEM_RELEASE), VirtualFree(heap, 0, MEM_RELEASE);
  }
  // Electric cars: the two lines that follow the engine are flat, the others stay.
  {
    auto keep = cfg;
    openMenu(false);
    settle();
    auto drawn = [&](int shape, const char *electric) {
      cfg.v[Config::index("LineShape")] = shape, cfg.v[Config::index("BumpHeight")] = 14;
      receive(nullptr, {}, view("30"));
      receiveRevs(nullptr, {}, view("400006800"));
      receiveElectric(nullptr, {}, view(electric));
      for (int i = 0; i < 12; i++) // it rises in a tenth of a second
        hud(nullptr, &d), Sleep(20);
      const Samples::Now *a = samples.now.data();
      double top = 0;
      for (size_t i = 0; i < samples.now.size() / 2; i++)
        top = max(top, a[i].up);
      return top;
    };
    assert(drawn(EngineWave, "0") > 3 && drawn(EngineRumble, "0") > 3 && drawn(Wave, "1") > 3);
    assert(drawn(EngineWave, "1") < .5 && drawn(EngineRumble, "1") < .5 && drawn(FirstPattern, "1") > 2);
    receiveElectric(nullptr, {}, view("0"));
    cfg = keep;
    receive(nullptr, {}, view("-1"));
    receiveRevs(nullptr, {}, view("-1"));
    openMenu(true);
    settle();
  }
  // Engine rumble: the line dances with the engine.
  {
    auto dance = [&](auto rpm) { // over 2 seconds: the highest point, and how far a place moves up and down
      Motion m;
      Sample q;
      q.id = 5, q.limit = 7000, q.speed = 30;
      map<int, pair<double, double>> range;
      double top = 0;
      for (int i = 0; i < 240; i++) {
        q.rpm = rpm(i / 60.);
        m.update(q, 1 / 60.);
        const Curve c{EngineRumble, 214, 20, 6, 14, m.bar, m.roll, &Rumble::now(m.bar, m.work, m.beat)};
        for (int u = 40; i >= 120 && u < 180; u += 4) {
          const double h = c.up(u);
          auto &r = range.try_emplace(u, h, h).first->second;
          r = {min(r.first, h), max(r.second, h)}, top = max(top, h);
        }
      }
      double moved = 0;
      for (auto &r : range)
        moved += (r.second.second - r.second.first) / range.size();
      return pair{top, moved};
    };
    const auto off = dance([](double) { return 0.; }), idle = dance([](double) { return 900.; }), cruise = dance([](double) { return 3500.; }),
               high = dance([](double) { return 6500.; }), pull = dance([](double t) { return 1500 + 1300 * t; });
    printf("Dance of 14: off %.1f, idle %.1f, cruise %.1f, pulling %.1f, high %.1f\n", off.second, idle.second, cruise.second, pull.second, high.second);
    fflush(stdout);
    assert(off.first < .3 && idle.second > 2 && cruise.second > 5 && pull.second > cruise.second && high.second > 8);
  }
  // Gear changes, from revs and road speed alone, as in the game.
  {
    auto keep = cfg;
    cfg = {};
    auto set = [&](const char *n, double v) { cfg.v[Config::index(n)] = v; };
    // A drive: revs follow the speed through six gears, as the engine does. Returns how many
    // changes were seen, and the lowest and later line after the first.
    struct Drive {
      int seen = 0;
      double low = 1, lowAt = 0, back = 0;
    };
    auto drive = [&](int fps, auto speedAt, auto gearAt, double seconds) {
      Motion m;
      Sample q;
      q.id = 9, q.limit = 7000;
      Drive o;
      double revs = NAN, hitAt = NAN, before = NAN;
      for (int i = 0; i < seconds * fps; i++) {
        const double t = double(i) / fps, v = speedAt(t);
        const double want = clamp(v * array<double, 7>{0, .075, .046, .033, .025, .02, .0165}[gearAt(t)], .12, 1.);
        revs = isfinite(revs) ? revs + (want - revs) * (1 - exp(-1. / fps / .04)) : want;
        q.speed = v, q.rpm = floor(revs * 7000);
        const double f = m.update(q, 1. / fps);
        if (m.slam.t == m.slam.t && m.slam.t <= 1. / fps + 1e-9 && (isnan(before) || m.slam.t < before))
          o.seen++, hitAt = isnan(hitAt) ? t : hitAt;
        before = m.slam.t;
        if (o.seen == 1 && f / max(.01, m.bar) < o.low)
          o.low = f / m.bar, o.lowAt = t - hitAt;
        if (o.seen == 1 && !o.back && t > hitAt + .1 && f > m.bar - .01)
          o.back = t - hitAt;
      }
      return o;
    };
    set("Erratic", 0);
    for (int fps : {30, 60, 144}) {
      const Drive up = drive(fps, [](double t) { return 8 + 4 * t; }, [](double t) { return t < 1 ? 1 : t < 3 ? 2 : 3; }, 5);
      const Drive down = drive(fps, [](double t) { return 24 - 3 * t; }, [](double t) { return t < 1.5 ? 3 : 2; }, 3);
      const Drive lift = drive(fps, [](double t) { return t < 1 ? 15 + 3 * t : 18 - 4 * (t - 1); }, [](double) { return 2; }, 3);
      const Drive brake = drive(fps, [](double t) { return max(0., 20 - 10 * t); }, [](double) { return 3; }, 3);
      const Drive launch = drive(fps, [](double t) { return min(12., 9 * t); }, [](double) { return 1; }, 2);
      printf("Gear changes at %d fps: up %d, down %d, lifting %d, braking %d, launch %d; lowest %.2f after %.2f s, back after %.2f s\n", fps, up.seen, down.seen, lift.seen, brake.seen, launch.seen, up.low, up.lowAt, up.back);
      fflush(stdout);
      assert(up.seen == 2 && down.seen == 1 && !lift.seen && !brake.seen && !launch.seen);
      assert(up.low < .62 && up.lowAt < .13 && up.back > .5 && up.back < .85);
    }
    set("ShiftSlam", 0);
    assert(!drive(60, [](double t) { return 8 + 4 * t; }, [](double t) { return t < 1 ? 1 : 2; }, 2).seen);
    // Acceleration: harder is faster, coasting goes back, standing is still.
    set("FlowBy", 4);
    auto flow = [&](double from, double gain) {
      Motion m;
      Sample q;
      q.id = 9, q.limit = 7000, q.rpm = 3000;
      double at = 0;
      for (int i = 0; i < 120; i++) {
        q.speed = max(0., from + gain * i / 60);
        m.update(q, 1 / 60.);
        if (i == 59)
          at = m.flow;
      }
      return m.flow - at; // in the second second
    };
    const double hard = flow(10, 5), soft = flow(10, 1.5), coast = flow(20, 0), brakes = flow(30, -8), rest = flow(0, 0);
    printf("Flow by acceleration: hard %.0f, soft %.0f, coasting %.0f, braking %.0f, standing %.1f\n", hard, soft, coast, brakes, rest);
    fflush(stdout);
    assert(hard > soft + 50 && soft > 30 && coast < -10 && coast > -60 && brakes < coast - 50 && rest == 0);
    set("FlowReverse", 0);
    assert(flow(20, 0) > 10 && flow(30, -8) > 10);
    // Sparks: only at extreme revs, few, small, and soon gone.
    auto sparks = [&](double revs, double on) {
      set("Sparks", on);
      Motion m;
      Sample q;
      q.id = 9, q.limit = 7000, q.speed = 30, q.rpm = revs * 7000;
      size_t most = 0;
      for (int i = 0; i < 120; i++)
        m.update(q, 1 / 60.), most = max(most, m.sparks.list.size());
      for (auto &n : m.sparks.list)
        assert(abs(n.x) < 20 && abs(n.y) < 25 && n.life < .5);
      q.rpm = 3000;
      for (int i = 0; i < 40; i++)
        m.update(q, 1 / 60.);
      assert(m.sparks.list.empty());
      return most;
    };
    assert(!sparks(1, 0) && !sparks(.85, 1) && sparks(1, 1) >= 3 && sparks(1, 1) <= 12);
    svg.open("shots/sparks.svg");
    svg << "<svg xmlns='http://www.w3.org/2000/svg' width='1640' height='420'><rect width='1640' height='420' fill='#3a4750'/>\n";
    for (int n = 0; n < 8; n++) {
      cfg = {};
      set("Sparks", 1), set("SparkAmount", n < 4 ? .5 : 1), set("EngineIcon", 0), set("FuelIcon", 0), set("UnitY", 60), set("Arrow", 0);
      set("Thickness", n % 2 ? 6 : 3.5), set("LineShape", n % 4 == 3 ? 6 : 0);
      Sample q;
      q.id = 600 + n, q.speed = 50, q.rpm = 6900, q.limit = 7000;
      Motion saved = motion;
      motion = {};
      double f = 0;
      for (int i = 0; i < 50 + 7 * n; i++)
        f = motion.update(q, 1 / 60.);
      Canvas{&d, 10. + 405 * (n % 4), 10. + 200 * (n / 4), 1.2, 1}.paint(q, f);
      motion = saved;
    }
    svg << "</svg>";
    svg.close();
    cfg = keep;
  }
  // Patterns: what moves them and what raises them.
  {
    auto keep = cfg;
    auto set = [&](const char *n, double v) { cfg.v[Config::index(n)] = v; };
    auto drive = [&](double speed, double revs, bool electric = false) { // after a second
      Motion m;
      Sample q;
      q.id = 8, q.limit = 7000, q.speed = speed, q.rpm = revs * 7000, q.electric = electric;
      for (int i = 0; i < 60; i++)
        m.update(q, 1 / 60.);
      return m;
    };
    const double mph = 1 / 2.2369363;
    assert(schema[Config::index("LineShape")].hi == FirstPattern + PatternCount - 1);
    assert(drive(0, .9).flow == 0 && abs(drive(60 * mph, .1).flow - 120) < 1 && abs(drive(120 * mph, .1).flow - 240) < 1);
    assert(abs(drive(300 * mph, .1).flow - 240) < 1); // no faster than at the full speed
    set("FlowBack", 1);
    assert(abs(drive(60 * mph, .1).flow + 120) < 1);
    set("FlowBack", 0), set("FlowBy", 2);
    assert(drive(60 * mph, .9).flow > 190 && drive(60 * mph, .9, true).flow < 125); // no revs in an electric car
    set("FlowBy", 0);
    assert(abs(drive(0, .1).flow - 120) < 1);
    set("PatternLength", 16), set("FlowPace", 3), set("FlowBy", 1);
    assert(abs(drive(120 * mph, .1).flow - 128) < 1); // 8 repeats
    assert(drive(60 * mph, .5).drive(1, false, 1) == .5 && drive(60 * mph, .5).drive(0, false, 1) == 1);
    cfg = keep;
    // For the eye: every pattern at three speeds, then with other settings and streaks.
    svg.open("shots/patterns.svg");
    svg << "<svg xmlns='http://www.w3.org/2000/svg' width='1960' height='1120'><rect width='1960' height='1120' fill='#3a4750'/>\n";
    for (int row = 0; row < PatternCount; row++)
      for (int column = 0; column < 4; column++) {
        cfg = {};
        set("LineShape", FirstPattern + row), set("BumpHeight", 14), set("Thickness", 5), set("Width", 250), set("UnitY", 60), set("EngineIcon", 0), set("FuelIcon", 0);
        if (column == 3)
          set("PatternLength", 26 + 8 * row), set("PatternSharp", 1), set("PatternLean", row % 2 ? -.8 : .8), set("PatternMix", .4), set("Streaks", .9), set("PatternGrow", 0);
        Sample q;
        q.id = 300 + row * 4 + column, q.speed = array<double, 4>{15, 60, 120, 90}[column] * mph, q.rpm = 6400, q.limit = 7000;
        Motion saved = motion;
        motion = {};
        double f = 0;
        for (int i = 0; i < 20; i++)
          f = motion.update(q, .01);
        Canvas{&d, 10. + 485 * column, 5. + 183 * row, 1.4, 1}.paint(q, f);
        motion = saved;
      }
    svg << "</svg>";
    svg.close();
    cfg = keep;
  }
  // Moving colors: off changes nothing; each style moves, stays a color, never jumps, and keeps
  // the line in few enough pieces. A liquid swings back to rest.
  {
    const auto keep = cfg;
    const auto was = motion;
    cfg = {};
    auto set = [](const char *k, double v) { cfg.v[Config::index(k)] = v; };
    const double whole = 234;
    auto apart = [](Tint a, Tint b) { return double(max({abs(a.r - b.r), abs(a.g - b.g), abs(a.b - b.b)})); };
    bool bad = false;
    living.make(colors(), whole, 5, 1);
    for (double u = 0; u <= whole; u += .7)
      assert(apart(living(u, whole), gradient(u / whole)) == 0);
    for (int style = 1; style < ColorMoveCount; style++)
      for (double span : {.2, .8, 3.}) // ends of the setting
        for (double back : {0., 1.}) {
          set("ColorMove", style), set("ColorSpan", span), set("ColorBack", back);
          vector<Tint> before, first;
          double moved = 0, jump = 0;
          for (int i = 0; i < 240; i++) {
            living.make(colors(), whole, 1000 + i / 60., 0);
            vector<Tint> now;
            for (double u = -3; u <= whole + 3; u += 3)
              now.push_back(living(u, whole));
            for (size_t n = 0; n < now.size(); n++) {
              for (float c : {now[n].r, now[n].g, now[n].b})
                assert(c >= 0 && c <= 1);
              if (i)
                jump = max(jump, double(apart(now[n], before[n]))), moved = max(moved, double(apart(now[n], first[n])));
            }
            if (!i)
              first = now;
            before = now;
          }
          if (!(moved > .1 && jump < (span < .5 ? .45 : .2)))
            fprintf(stderr, "style %d span %.1f back %.0f: moved %.2f, jump %.2f\n", style, span, back, moved, jump), bad = true;
        }
    assert(!bad);
    static int pieces;
    vise_draw_api_v1 plain = d;
    plain.draw_rect = [](void *, float, float, float, float, float, float, float, float, float) { pieces++; };
    int most = 0;
    for (int style = 0; style < ColorMoveCount; style++) {
      cfg = {}, set("ColorMove", style), pieces = 0;
      for (int i = 0; i < 20; i++) {
        living.make(colors(), whole, i * .4, 0);
        Ribbon{&plain, 100, 200, 1, 1}.paint({SoftBend, 214, 20, 6, 0, 0, 0}, 0, whole, 3.5, [&](double u) { return make_pair(living(u, whole), 1.); });
      }
      most = max(most, pieces / 20);
    }
    printf("Moving colors: at most %d pieces\n", most);
    assert(most < 900);
    cfg = {}, set("ColorMove", LiquidColors);
    Motion m;
    Sample s{};
    s.id = 7, s.engine = true, s.running = 1, s.rpm = 3000, s.limit = 6500, s.norm = NAN, s.gear = -1;
    double swung = 0;
    for (int i = 0; i < 900; i++) { // hard acceleration for two seconds, then steady
      s.speed = min(i, 120) / 60. * 6;
      m.update(s, 1 / 60.);
      swung = max(swung, abs(m.tilt));
    }
    assert(swung > .4 && swung <= 2 && abs(m.tilt) < .02 && m.tint > 10);
    set("ColorPace", 0);
    const double held = m.tint;
    m.update(s, .1);
    assert(m.tint == held);
    cfg = keep, motion = was;
  }
  // The background: a border at 2 px, never smaller when it grows, and one rounded box in the
  // end; only around what is chosen; worked out only when something changed.
  {
    const auto keep = cfg;
    const auto was = motion;
    static map<uint32_t, pair<int, int>> pictures;
    static vector<uint8_t> last;
    static bool room;
    static float left, top;
    vise_draw_api_v1 e = d;
    e.create_canvas = [](void *, uint32_t w, uint32_t h) -> uint32_t {
      static uint32_t next = 900;
      assert(w > 0 && h > 0 && w <= 1024 && h <= 1024);
      if (!room)
        return 0;
      pictures[++next] = {int(w), int(h)};
      return next;
    };
    e.update_canvas = [](void *, uint32_t id, const uint8_t *p, size_t n, uint32_t) -> int32_t {
      if (!pictures.count(id))
        return 0;
      assert(size_t(pictures[id].first) * pictures[id].second * 4 == n);
      last.assign(p, p + n);
      return 1;
    };
    e.draw_canvas = [](void *, uint32_t id, float x, float y, float, float, float, float, float, float) -> int32_t {
      if (!pictures.count(id))
        return 0;
      left = x, top = y;
      return 1;
    };
    e.destroy_canvas = [](void *, uint32_t id) { pictures.erase(id); };
    backing.stop(), backing.close(&d), backing.off(&d), backing.again = {}, room = true, pictures.clear();
    backing.alone = true;
    const vector<uint8_t> square(20 * 20, 255);
    auto frame = [&](double grow, int parts, double z = 1) {
      backing.draw(&e, 200, 100, 0, .3, 1);
      if (!backing.open)
        return;
      backing.element(parts & 1), backing.dab(square, 1, 230, 130, 20, 20);
      backing.element(parts & 2), backing.stick(300, 180, 400, 180, 6);
      backing.element(parts & 4), backing.stick(300, 120, 330, 150, 4);
      backing.finish(&e, grow, z);
    };
    auto solid = [&](int x, int y) { // of a pixel of the screen
      const int i = x - 200 - backing.shownX, j = y - 100 - backing.shownY;
      return i < 0 || j < 0 || i >= backing.madeW || j >= backing.madeH ? 0 : int(last[(size_t(j) * backing.madeW + i) * 4 + 3]);
    };
    vector<int> before(300 * 300);
    for (int grow = 1; grow <= 40; grow++) {
      frame(grow, 7);
      int shrunk = 0;
      for (int y = 0; y < 300; y++)
        for (int x = 0; x < 300; x++) {
          const int now = solid(x + 160, y + 40);
          shrunk += now + 40 < before[y * 300 + x];
          before[y * 300 + x] = now;
        }
      assert(!shrunk);
      assert(solid(240, 140) == 255 && solid(350, 180) == 255); // under the elements
      if (grow <= 8) { // as far as it says, and no further
        assert(solid(229 - grow + 2, 140) > 200 && solid(229 - grow - 1, 140) < 60);
        assert(solid(350, 183 + grow - 2) > 200 && solid(350, 183 + grow + 2) < 60);
        assert(solid(270, 165) == 0);
      }
      if (grow >= 24) { // one box
        const int x0 = 230 - grow, y0 = 118 - grow, x1 = 403 + grow, y1 = 183 + grow;
        for (int x = x0 + 18; x < x1 - 18; x += 5)
          assert(solid(x, y0 + 1) == 255 && solid(x, y1 - 2) == 255 && solid(x, y0 - 2) == 0 && solid(x, y1 + 1) == 0);
        for (int y = y0 + 18; y < y1 - 18; y += 5)
          assert(solid(x0 + 1, y) == 255 && solid(x1 - 2, y) == 255 && solid(x0 - 2, y) == 0 && solid(x1 + 1, y) == 0);
        assert(solid(x0 + 1, y0 + 1) == 0 && solid(x1 - 2, y1 - 2) == 0 && solid(x0 + 60, y0 + 40) == 255); // round corners
      }
    }
    // The soft kind: dark at an element, always fainter further out, without an edge anywhere,
    // and gone before its picture ends.
    for (double z : {1., 2.4})
      for (double grow : {4., 14., 36., 60.}) {
        backing.off(&e);
        backing.draw(&e, 200, 100, 0, .3, 1);
        backing.element(1), backing.stick(700, 400, 900, 400, 6);
        backing.finish(&e, grow, z, true);
        const double step = backing.shownStep, reach = grow * z;
        auto at = [&](double y) {
          const int i = int((800 - 200 - backing.shownX) / step), j = int((y - 100 - backing.shownY) / step);
          return i < 0 || j < 0 || i >= backing.madeW || j >= backing.madeH ? 0 : int(last[(size_t(j) * backing.madeW + i) * 4 + 3]);
        };
        assert(at(400) > 150);
        for (double y = 400; y < 400 + reach * 1.5 + 10; y += step) {
          assert(at(y + step) <= at(y) + 1);
          if (reach >= 14)
            assert(at(y) - at(y + step) <= 255 * 1.6 * step / (reach * .3));
        }
        assert(at(403 + reach * .3) > 25 && at(403 + reach * 1.1 + 3) < 6);
        for (int i = 0; i < backing.madeW; i++)
          assert(last[size_t(i) * 4 + 3] < 4);
        for (int j = 0; j < backing.madeH; j++)
          assert(last[size_t(j) * backing.madeW * 4 + 3] < 4);
      }
    backing.off(&e), frame(40, 7);
    int made = backing.made;
    for (int i = 0; i < 20; i++)
      frame(40, 7);
    assert(backing.made == made && pictures.size() == 1); // nothing new, nothing done
    for (int i = 0; i < 3; i++)
      frame(4, 6);
    assert(solid(240, 140) == 0 && solid(350, 180) == 255); // left out
    for (int i = 0; i < 3; i++)
      frame(4, 0);
    assert(backing.blank);
    // A box glides to a new size. Far apart and large it still fits a canvas.
    backing.off(&e), frame(30, 1), frame(30, 3);
    assert(backing.made > made);
    for (double z : {1., 3., 5.})
      for (double grow : {2., 12., 40.}) {
        backing.draw(&e, 0, 0, 0, .3, 1);
        backing.element(1), backing.stick(20, 20, 3800, 2000, 5), backing.stick(5, 5, 5, 5, 0);
        backing.finish(&e, grow, z);
      }
    room = false, backing.off(&e), frame(4, 7); // no canvas left: known, and no harm
    assert(backing.missing && pictures.empty());
    room = true, backing.again = {}, frame(4, 7);
    assert(!backing.missing && pictures.size() == 1);
    // The real thing, on its thread: with every font and style, all elements, and off again.
    backing.alone = false, backing.off(&e);
    cfg = {}, V(Backing) = 1;
    made = backing.made;
    auto ownType = Type{};
    auto ownPlate = Plate{};
    auto ownLabel = Label{};
    auto ownIcons = IconPictures{};
    swap(type, ownType), swap(plate, ownPlate), swap(unitLabel, ownLabel), swap(iconPictures, ownIcons);
    for (int font = 0; font < faceCount; font++) {
      V(Font) = font, V(BackingStyle) = font % 2, V(BackingReach) = 1 + font * 4, V(Info) = 1, V(LineShape) = font, V(EngineIcon) = 2;
      Sample s;
      s.id = 5, s.engine = true, s.running = 1, s.limit = 6500, s.health = .5, s.fuel = .4, s.brake = true, s.speed = 20;
      strcpy_s(s.label, "\xC3\x9C" "ber Dr");
      for (int i = 0; i < 12; i++) {
        s.rpm = 3000 + 280 * i;
        const double f = motion.update(s, .016);
        Canvas{&e, 100, 100, 1.4, 1}.paint(s, f);
        Sleep(2);
      }
      assert(backing.sentDabs.size() + backing.sentSticks.size() > 60);
    }
    assert(backing.made > made + faceCount * 2 && backing.thread);
    Sample s;
    s.id = 5, s.speed = 20;
    const double around = Canvas::around();
    assert(backing.id && around > 0);
    V(Beneath) = 1; // the game cannot draw it, so the menu does not show it
    Canvas{&e, 100, 100, 1.4, 1}.paint(s, .5);
    assert(!backing.id && !backing.missing && !Canvas::around());
    V(Beneath) = 0;
    for (int i = 0; i < 40 && !backing.id; i++)
      Canvas{&e, 100, 100, 1.4, 1}.paint(s, .5), Sleep(5);
    assert(backing.id && Canvas::around() == around);
    V(Backing) = 0;
    Canvas{&e, 100, 100, 1.4, 1}.paint(s, .5);
    assert(!backing.id && !backing.missing);
    backing.stop();
    printf("Background: %d pictures\n", backing.made);
    cfg = keep, motion = was;
    show.stop(), swap(type, ownType), swap(plate, ownPlate), swap(unitLabel, ownLabel), swap(iconPictures, ownIcons);
  }
  // The big effects: each paints a picture that fits VISE, at both ends of the settings, and in
  // time; the thread hands it over; none left, off and the end of the plugin are all handled.
  {
    const auto keep = cfg;
    const auto was = motion;
    cfg = {};
    auto set = [](const char *k, double v) { cfg.v[Config::index(k)] = v; };
    static map<uint32_t, size_t> pictures;
    static int filled, drawn;
    static bool room;
    vise_draw_api_v1 e = d;
    e.create_canvas = [](void *, uint32_t w, uint32_t h) -> uint32_t {
      static uint32_t next = 500;
      assert(w > 0 && h > 0 && w <= 1024 && h <= 1024);
      if (!room)
        return 0;
      pictures[++next] = size_t(w) * h * 4;
      return next;
    };
    e.update_canvas = [](void *, uint32_t id, const uint8_t *p, size_t n, uint32_t) -> int32_t {
      if (!pictures.count(id))
        return 0;
      assert(pictures[id] == n), filled++;
      return p != nullptr;
    };
    e.draw_canvas = [](void *, uint32_t id, float x, float y, float w, float h, float, float, float, float a) -> int32_t {
      if (!pictures.count(id))
        return 0;
      assert(isfinite(x) && isfinite(y) && w > 0 && h > 0 && a > 0), drawn++;
      return 1;
    };
    e.destroy_canvas = [](void *, uint32_t id) { pictures.erase(id); };
    pictures.clear(), room = true;
    show.close(&d), show.again = {}, show.wait = 0;
    auto frame = [&](double tip, double dt, double push) {
      const Curve c{SoftBend, V(Width), V(Incline) * .70710678, 6, 0, 0, 0};
      static double t = 0;
      t += dt;
      living.make(colors(), c.total(), t, 0);
      show.draw(&e, c, {int(V(ColorMove)), t, tip * c.total(), c.total(), tip, push, .5, fmod(t, 2) < dt ? 1. : 0., V(ColorWild), dt, false}, 400, 300, 1.25, 1);
    };
    show.alone = true;
    double slowest = 0;
    for (int style = 1; style < ColorMoveCount; style++)
      for (double size : {.05, 1., 2.})
        for (double width : {80., 250.}) {
          set("ColorMove", style), set("ColorWild", size), set("Width", width), set("Incline", width == 80 ? 0 : 55);
          double lit = 0, changed = 0;
          vector<uint8_t> before;
          for (int i = 0; i < 90; i++) {
            const auto start = chrono::steady_clock::now();
            frame(i < 5 ? 0 : i < 10 ? .01 : .5 + .5 * sin(i * .1), i % 30 == 7 ? .25 : 1 / 60., sin(i * .3));
            slowest = max(slowest, chrono::duration<double, milli>(chrono::steady_clock::now() - start).count());
            for (size_t n = 3; n < show.rgba.size(); n += 4)
              lit += show.rgba[n], changed += before.size() == show.rgba.size() ? abs(show.rgba[n] - before[n]) : 0;
            before = show.rgba;
            for (int side : {0, show.w - 1}) // nothing is cut off
              for (int j = 0; j < show.h; j++)
                assert(show.rgba[(size_t(j) * show.w + side) * 4 + 3] < 8);
            assert(show.dots.size() <= 95 && pictures.size() == 1 && !show.missing);
          }
          assert(lit > 0 && changed > 0);
        }
    // By the thread: pictures come, the overlay never waits.
    show.alone = false, set("Width", 214), set("ColorWild", 1), set("ColorMove", Embers), filled = drawn = 0;
    for (int i = 0; i < 60; i++)
      frame(.8, 1 / 60., 0), Sleep(3);
    assert(filled > 30 && drawn > 40 && show.thread);
    set("ColorMove", 0), frame(.8, .016, 0); // off: the picture is given back
    assert(pictures.empty() && !show.missing);
    set("ColorMove", Nitro), room = false; // none left: known, tried again later, no harm
    for (int i = 0; i < 20; i++)
      frame(.8, .02, 0), Sleep(3);
    assert(show.missing && pictures.empty());
    room = true, show.again = {};
    for (int i = 0; i < 20; i++)
      frame(.8, .02, 0), Sleep(3);
    assert(!show.missing && pictures.size() == 1);
    show.stop(); // in the middle of it, and it can start again
    assert(!show.thread);
    for (int i = 0; i < 20; i++)
      frame(.8, .02, 0), Sleep(3);
    assert(show.thread);
    show.stop(), show.close(&e), show.dots.clear();
    printf("Big effects: slowest picture %.2f ms, on its own thread\n", slowest);
    testRadio(e);
    cfg = keep, motion = was;
  }
  // The update check: versions, addresses, and a toast for ten seconds, once.
  {
    using namespace update;
    assert(newer("1.0.1", "1.0") && newer("v1.1", "1.0.9") && newer("1.0.10", "1.0.9") && newer("2", "1.9.9"));
    assert(!newer("1.0", "1.0") && !newer("1.0.0", "1.0") && !newer("1.0", "1.0.1") && !newer("", "1.0"));
    for (const char *bad : {"", "v", "1.", ".1", "1..2", "1.0-beta", "1.0.0.0.0", "-1", "99999999999", "latest"})
      assert(!newer(bad, "0"));
    const string home = "https://" + string(REPO);
    assert(versionIn(home + "/releases/tag/v1.0.1") == "1.0.1" && versionIn(home + "/releases/tag/2.0") == "2.0");
    for (const string &bad : {string(), home + "/releases", home + "/releases/tag/", home + "/releases/tag/v1.0<b>", string("https://github.com/other/Mod/releases/tag/v9"), "http://" + string(REPO) + "/releases/tag/v9"})
      assert(versionIn(bad).empty());
    auto keep = cfg;
    static string said;
    static double middle;
    openMenu(false);
    settle();
    middle = d.viewport_width / 2;
    auto plain = d.draw_text;
    auto sized = d.draw_text_px;
    d.draw_text_px = [](void *, float x, float, vise_str_view_t v, float, int32_t, float, float, float, float, int32_t) { said += string(v.data, v.len) + "|"; if (!(x > middle)) fprintf(stderr, "text at %.0f, middle %.0f: %.*s\n", x, middle, int(v.len), v.data), abort(); };
    cfg = {};
    receive(nullptr, {}, view("-1")); // on foot, or still loading
    const auto lasts = [&](const char *found) { // how long it shows
      said.clear(), latest = found, answered = true, toast = {};
      double time = 0;
      for (int i = 0; i < 900; i++) {
        said.clear();
        toast.show(&d, 1, 1 / 60.);
        if (!said.empty())
          time += 1 / 60.;
      }
      assert(toast.over && !toast.seat.held);
      return time;
    };
    assert(!lasts("") && !lasts(VERSION) && !lasts("0.9"));
    const double time = lasts("99.1");
    printf("Update toast: %.2f s\n", time);
    assert(abs(time - 10) < .1);
    cfg.v[Config::index("CheckForUpdates")] = 0;
    assert(!lasts("99.1"));
    cfg = {};
    toast = {};
    Seat first; // another mod's toast is up: this one goes below it
    first.take();
    toast.show(&d, 1, .016);
    assert(first.row == 0 && toast.seat.row == 1);
    first.leave();
    toast.close(), toast = {};
    cfg.v[Config::index("Enabled")] = 0; // through the real frame, also with the speedometer off
    for (int i = 0; i < 3; i++)
      said.clear(), hud(nullptr, &d), Sleep(20);
    assert(said.find("Gaugeworks|") == 0 && said.find(string(VERSION) + "|->|99.1|") != string::npos && said.find("Get updates @ github.com/nfmous/Gaugeworks|") != string::npos);
    cfg = {};
    d.draw_text = plain, d.draw_text_px = sized;
    toast.t = 5;
    shoot("shots/update.svg", 1920, 1080);
    toast.close();
    openMenu(true);
    settle();
    cfg = keep;
  }
  // The engine start: dashes, 0, up, down, while the line fills and drains, all in time.
  {
    auto keep = cfg;
    auto set = [&](const char *n, double v) { cfg.v[Config::index(n)] = v; };
    set("StartTime", 2);
    int ride = 100;
    struct Seen {
      double dash = 0, zero = 0, top = 0, topAt = 0, fill = 0, fillAt = 0, half = 0, end = 0;
    };
    // Off for a second, then on. Everything is measured from there.
    auto start = [&](int before, double mps) {
      Ignition g;
      Seen r;
      ride++;
      for (int i = 0; i < 60; i++) {
        g.update(ride, before, mps, 1 / 60.);
        if (before == 0)
          assert(g.dashes && g.waiting && !g.blip);
      }
      if (before == 1)
        assert(!g.active());
      double last = 0;
      for (int i = 0; i < 240; i++) {
        const double t = i / 60.;
        g.update(ride, 1, mps, 1 / 60.);
        if (g.active())
          r.end = t;
        if (g.dashes)
          r.dash = t, assert(!r.top);
        else if (g.active() && g.sweep < .5 && !r.top)
          r.zero = t;
        if (g.sweep > r.top)
          r.top = g.sweep, r.topAt = t;
        if (g.blip > r.fill)
          r.fill = g.blip, r.fillAt = t;
        if (r.fill > .99 && t > r.fillAt && g.blip > .5)
          r.half = t;
        assert(abs(g.blip - last) < .15), last = g.blip; // no jump
      }
      return r;
    };
    const Seen r = start(0, 0);
    printf("Engine start: dashes to %.2f s, 0 to %.2f, %.0f at %.2f, line full at %.2f, half at %.2f, over at %.2f\n", r.dash, r.zero, r.top, r.topAt, r.fillAt, r.half, r.end);
    fflush(stdout);
    assert(r.dash > .2 && r.zero > r.dash && r.top > 119 && r.topAt > r.zero && r.topAt < 1.1 && r.fill > .99 && r.fillAt < .35 && r.half > .9 && r.end < 2.01);
    assert(start(1, 0).end == 0 && start(0, 20).end == 0); // already on; or already moving
    set("StartUp", 0);
    {
      Ignition g;
      g.update(1, 0, 0, .02);
      assert(!g.active() && !g.waiting);
      g.update(1, 1, 0, .02);
      assert(!g.active());
    }
    set("StartUp", 2);
    {
      Ignition g;
      g.update(1, 1, 0, .02);
      assert(isfinite(g.t));
    }
    set("StartUp", 1);
    { // the engine was on: dashes for a moment, then the real speed; a stall and a restart sweep again
      Ignition g;
      g.update(1, 1, 0, .02);
      assert(g.dashes);
      for (int i = 0; i < 20; i++)
        g.update(1, 1, 0, .02);
      assert(!g.active());
      // A crash kills it at speed: the real speed while it rolls, dashes once it stands.
      for (double mps : {20., 10., 3., 1.})
        for (int i = 0; i < 25; i++)
          g.update(1, 0, mps, .02), assert(!g.dashes && !g.waiting && !g.sweep && !g.blip);
      for (int i = 0; i < 100; i++)
        g.update(1, 0, i % 2, .02), assert(g.dashes && g.waiting); // no flicker when nudged
      g.update(1, 0, 5, .02);
      assert(!g.dashes); // rolling down a hill
      g.update(1, 0, 0, .02);
      assert(g.dashes);
      g.update(1, 1, 0, .02);
      assert(isfinite(g.t) && g.blip == 0 && !g.waiting);
      for (int i = 0; i < 20; i++)
        g.update(1, 1, 0, .02);
      assert(g.sweep > 0 || g.blip > .5);
      for (int i = 0; i < 100; i++)
        g.update(1, 1, 0, .02);
      assert(!g.active());
      for (int i = 0; i < 10; i++)
        g.update(1, 0, 0, .02), assert(!g.dashes); // off for a blink only
      g.update(1, 1, 0, .02);
      assert(!g.active());
      set("StartUp", 0);
      for (int i = 0; i < 50; i++)
        g.update(1, 0, 0, .02), assert(!g.dashes && !g.waiting);
      set("StartUp", 1);
    }
    // Through the real way in, and only for a new time in a car, not after a cutscene.
    openMenu(false);
    settle();
    const int was = rides;
    receive(nullptr, {}, view("-3")), receive(nullptr, {}, view("0"));
    receive(nullptr, {}, view("-4")), receive(nullptr, {}, view("0"));
    assert(rides == was + 1);
    receiveStatus(nullptr, {}, view("\"1.000 0.800 0 0\""));
    hud(nullptr, &d);
    assert(motion.shown == Dashes && ignition.waiting);
    receiveStatus(nullptr, {}, view("\"1.000 0.800 0 1\""));
    int most = 0, dashed = 0;
    const auto began = chrono::steady_clock::now();
    while (chrono::steady_clock::now() - began < chrono::milliseconds(2050)) {
      receive(nullptr, {}, view("0")), receiveRevs(nullptr, {}, view("90006800"));
      receiveStatus(nullptr, {}, view("\"1.000 0.800 0 1\""));
      hud(nullptr, &d);
      dashed += motion.shown == Dashes, most = max(most, motion.shown);
      Sleep(10);
    }
    assert(dashed > 5 && most >= 118 && motion.shown == 0 && !ignition.active());
    { // no RPM number or label while the engine is off, nor before the first revs, and never "nan"
      static string said;
      auto plain = d.draw_text;
      auto sized = d.draw_text_px;
      auto held = cfg;
      d.draw_text = [](void *, float, float, vise_str_view_t v, float, float, float, float, float, int32_t) { said += string(v.data, v.len) + "|"; };
      d.draw_text_px = [](void *, float, float, vise_str_view_t v, float, int32_t, float, float, float, float, int32_t) { said += string(v.data, v.len) + "|"; };
      cfg = {}; // plain text, so it can be read back
      const auto frame = [&](const char *status, const char *turning) {
        said.clear();
        receive(nullptr, {}, view("0")), receiveRevs(nullptr, {}, view(turning)), receiveStatus(nullptr, {}, view(status));
        hud(nullptr, &d);
        return said;
      };
      for (int guess : {0, 1}) {
        set("Estimate", guess);
        for (int i = 0; i < 45; i++) // off long enough to count
          frame("\"1.000 0.800 0 0\"", "-1"), Sleep(10);
        for (const char *turning : {"-1", "6800", "90006800"}) { // not known, none, and still winding down
          const string s = frame("\"1.000 0.800 0 0\"", turning);
          printf("Engine off, estimate %d, revs %s: %s\n", guess, turning, s.c_str());
          fflush(stdout);
          assert(s.find("RPM") == string::npos && s.find("nan") == string::npos && motion.shown == Dashes);
        }
        string s = frame("\"1.000 0.800 0 1\"", "-1"); // it runs, but its revs are not known yet
        assert(ignition.active());
        assert(s.find("RPM") == string::npos && s.find("nan") == string::npos);
        s = frame("\"1.000 0.800 0 1\"", "90006800");
        assert(s.find("900 RPM") != string::npos);
        s = frame("\"1.000 0.800 0 -1\"", "90006800"); // the game does not say whether it runs
        assert(s.find("900 RPM") != string::npos);
        frame("\"1.000 0.800 0 0\"", "-1");
      }
      cfg = held, d.draw_text = plain, d.draw_text_px = sized;
    }
    // For the eye.
    svg.open("shots/start.svg");
    svg << "<svg xmlns='http://www.w3.org/2000/svg' width='1640' height='420'><rect width='1640' height='420' fill='#3a4750'/>\n";
    for (int n = 0; n < 8; n++) {
      cfg = {};
      set("SpeedFont", n == 7 ? 8 : 0), set("EngineIcon", 0), set("Width", 250), set("UnitY", 60), set("Thickness", 5);
      Sample q;
      q.id = 500 + n, q.speed = 0, q.rpm = 900, q.limit = 7000;
      Motion saved = motion;
      motion = {};
      Ignition g;
      const double p = array<double, 8>{0, .07, .16, .3, .42, .65, .95, 0}[n];
      double f = motion.update(q, .01);
      g.show(p);
      motion.shown = g.dashes ? Dashes : int(lround(g.sweep)), f = max(f, g.blip);
      Canvas{&d, 10. + 405 * (n % 4), 10. + 200 * (n / 4), 1.2, 1}.paint(q, f);
      motion = saved;
    }
    svg << "</svg>";
    svg.close();
    cfg = keep;
    receive(nullptr, {}, view("-1")), receiveRevs(nullptr, {}, view("-1"));
    openMenu(true);
    settle();
  }
  // Every place for the icons, in the default look and in the one the user plays with.
  {
    auto keep = cfg;
    auto set = [&](const char *n, double v) { cfg.v[Config::index(n)] = v; };
    svg.open("shots/icons.svg");
    svg << "<svg xmlns='http://www.w3.org/2000/svg' width='1640' height='1120'><rect width='1640' height='1120' fill='#3a4750'/>\n";
    for (int look = 0; look < 2; look++)
      for (int spot = 0; spot < 4; spot++)
        for (int brake = 0; brake < 2; brake++) {
          cfg = {};
          if (look)
            set("Font", 0), set("SpeedFont", 0), set("UnitFont", 0), set("RpmFont", 0), set("InfoFont", 0), set("SpeedSize", 80), set("Stroke", 3), set("Italic", 1), set("Tracking", 6), set("UnitSize", 32), set("UnitSpacing", 2), set("UnitX", 207), set("UnitY", 44), set("RpmSize", 16), set("ContextSize", 20), set("TextY", 131), set("Theme", 6), set("LineShape", 5), set("Softness", 4), set("BumpHeight", 14), set("Numeric", 1), set("Width", 250), set("Incline", 29.284), set("Thickness", 10), set("Arrow", 0);
          set("Info", 1), set("FuelStyle", 0), set("IconSpot", spot), set("BrakeSpot", brake ? spot ? spot : 1 : 0);
          Sample q;
          q.id = 77 + look * 8 + spot * 2 + brake, q.speed = 56, q.rpm = 6432, q.limit = 7000, q.gear = 3, q.top = 6;
          q.health = brake ? .3 : .6, q.fuel = brake ? .1 : .7, q.brake = true, q.electric = brake;
          strcpy_s(q.label, brake ? "Vice-Dale County Road" : "Ocean Dr");
          Motion saved = motion;
          motion = {};
          const double f = motion.update(q, .01);
          Canvas{&d, 30. + 400 * spot, 40. + 270 * (look * 2 + brake), 1.2, 1}.paint(q, f);
          motion = saved;
        }
    svg << "</svg>";
    svg.close();
    cfg = keep;
    // The fuel gauges: three styles, three places, from full to nearly empty.
    svg.open("shots/fuel.svg");
    svg << "<svg xmlns='http://www.w3.org/2000/svg' width='1640' height='1120'><rect width='1640' height='1120' fill='#3a4750'/>\n";
    for (int row = 0; row < 4; row++)
      for (int column = 0; column < 4; column++) {
        cfg = {};
        if (row == 3)
          set("Font", 0), set("SpeedFont", 0), set("UnitFont", 0), set("RpmFont", 0), set("InfoFont", 0), set("SpeedSize", 80), set("Stroke", 3), set("Italic", 1), set("Tracking", 6), set("UnitSize", 32), set("UnitSpacing", 2), set("UnitX", 207), set("UnitY", 44), set("RpmSize", 16), set("ContextSize", 20), set("TextY", 131), set("Theme", 6), set("LineShape", 5), set("Softness", 4), set("BumpHeight", 14), set("Numeric", 1), set("Width", 250), set("Incline", 29.284), set("Thickness", 10), set("Arrow", 0);
        set("Info", 1), set("FuelStyle", row == 3 ? column : row + 1), set("FuelSpot", row == 3 ? 0 : column % 3), set("IconSpot", row == 3 ? 2 : column == 3 ? 3 : 0);
        if (row == 3)
          set("IconY", 40);
        if (row == 2)
          set("FuelFill", 0x69dce1);
        Sample q;
        q.id = 177 + row * 4 + column, q.speed = 56, q.rpm = 6432, q.limit = 7000, q.gear = 3, q.top = 6;
        q.electric = row == 0 && column % 2;
        set("FuelLabel", row != 1 || column != 3), set("DialLabel", row >= 2 && column != 1), set("FuelLabelAt", row == 2 || row == 1 ? column : 0);
        if (row == 2 && column == 3)
          set("FuelLabelSize", 16), set("FuelLabelX", 6), set("FuelLabelY", -10);
        if (row == 0 && column == 3)
          set("FuelLength", 20);
        q.health = .6, q.fuel = row == 3 ? .726 : array<double, 4>{1, .5, .2, .06}[column], q.brake = true;
        strcpy_s(q.label, "Ocean Dr");
        Motion saved = motion;
        motion = {};
        const double f = motion.update(q, .01);
        Canvas{&d, 50. + 400 * column, 40. + 270 * row, 1.2, 1}.paint(q, f);
        motion = saved;
      }
    svg << "</svg>";
    svg.close();
    cfg = keep;
    // Through the real way in: they show, follow what the game says, and go when it stops saying it.
    openMenu(false);
    settle();
    auto count = [&](const char *status) {
      receive(nullptr, {}, view("30"));
      if (status)
        receiveStatus(nullptr, {}, view(status));
      for (auto &s : iconPictures.slots)
        s.key = "";
      hud(nullptr, &d);
      int n = 0;
      for (auto &s : iconPictures.slots)
        n += !s.key.empty();
      return n;
    };
    assert(V(FuelStyle) == FuelDial); // unless chosen otherwise
    set("FuelStyle", 0);
    for (int i = 0; i < 12; i++)
      count("\"1 1 0\""), Sleep(30);
    assert(count("\"1.000 0.800 0\"") == 1 && count("\"1.000 0.800 1\"") == 2 && count("\"0.700 0.800 1\"") == 3);
    assert(count("\"-1.000 -1.000 0\"") == 0);
    set("FuelIcon", 1), set("EngineIcon", 2), set("BrakeIcon", 0);
    assert(count("\"1.000 0.800 1\"") == 1 && count("\"1.000 0.100 1\"") == 2);
    { // The label: a switch for the bar and triangle, on, and one for the icon and dial, off.
      auto keep2 = cfg;
      auto row = [&](const char *name) {
        for (auto &m : meta)
          if (string_view(m.name) == name)
            return usable(m);
        return false;
      };
      cfg = {};
      for (int style = 0; style < 4; style++) {
        const bool flat = style == FuelBar || style == FuelTriangle;
        set("FuelStyle", style);
        assert(Canvas::named() == flat && row("FuelLabel") == flat && row("DialLabel") == !flat && row("FuelLabelSize") == flat);
        set("DialLabel", 1);
        assert(Canvas::named() && row("FuelLabelX") && row("FuelLabelAt"));
        // It goes where the gauge goes, on the chosen side, moved by its own X and Y.
        const Canvas::Place p{100, 50}, size = Canvas::iconSize(1);
        for (int at = 0; at < 4; at++) {
          set("FuelLabelAt", at);
          const auto t = Canvas::wordAt(p, 24), far_ = Canvas::wordAt({300, 80}, 24);
          assert(abs(far_.x - t.x - 200) < 1e-9 && abs(far_.y - t.y - 30) < 1e-9);
          assert(at == 0 ? t.y < p.y - size.y / 2 : at == 1 ? t.y - 8 > p.y + size.y / 2 : at == 2 ? t.x + 24 < p.x - size.x / 2 : t.x > p.x + size.x / 2);
          set("FuelLabelX", 7), set("FuelLabelY", -9);
          const auto moved = Canvas::wordAt(p, 24);
          assert(abs(moved.x - t.x - 7) < 1e-9 && abs(moved.y - t.y + 9) < 1e-9);
          set("FuelLabelX", 0), set("FuelLabelY", 0);
        }
        set("DialLabel", 0), set("FuelLabelAt", 0);
      }
      cfg = keep2;
    }
    { // The overlay has no canvas left, as other mods took them: the dial is still a dial.
      auto keep2 = cfg;
      set("FuelIcon", 2), set("FuelStyle", FuelDial), set("FuelLength", 20);
      auto look = [&] {
        for (auto &s : iconPictures.slots)
          s = {};
        pixels.clear(), painting = true;
        Canvas over{&d, 100, 100, 1.25, 1};
        over.gauge({100, 50}, .55, 0xffffff, 1);
        over.showPictures();
        painting = false;
        return pixels;
      };
      set("Shadow", 0), set("FuelBackAlpha", 0);
      auto real = d.create_canvas;
      auto draw = d.draw_canvas;
      static bool pictured;
      pictured = false;
      d.draw_canvas = [](void *, uint32_t id, float x, float y, float, float, float, float, float, float a) {
        if (!canvases.count(id))
          return 0;
        auto &[w, h, px] = canvases[id];
        pictured = true;
        for (int i = 0; i < w * h; i++)
          if (px[i * 4 + 3])
            pixels[{int(x) + i % w, int(y) + i / w}] = px[i * 4 + 3] / 255.f * a;
        return 1;
      };
      plate.slate.again = {};
      const auto usual = look();
      assert(pictured);
      plate.slate.lost(&d), plate.slate.again = {}, pictured = false;
      d.create_canvas = [](void *, uint32_t, uint32_t) { return 0u; };
      auto full = look();
      assert(!pictured && !plate.slate.id && full.size() == usual.size());
      for (auto &[at, a] : usual) // the same picture, to the rounding of a byte
        assert(full.count(at) && abs(full[at] - a) < .003);
      d.create_canvas = real, d.draw_canvas = draw;
      plate.slate.again = {};
      look();
      assert(plate.slate.id); // back as soon as there is one
      int top = 1 << 30, foot = 0;
      for (auto &[at, a] : usual)
        if (a > 0)
          top = min(top, at.second), foot = max(foot, at.second);
      assert(usual.size() > 60 && foot - top > 12); // as tall as a dial, not a bar
      cfg = keep2;
    }
    set("FuelBelow", .5), set("FuelStyle", FuelDial);
    assert(count("\"1.000 0.800 1\"") == 1 && count("\"1.000 0.450 1\"") == 2);
    Sleep(1050);
    assert(count(nullptr) == 0);
    cfg = keep;
    receive(nullptr, {}, view("-1"));
    openMenu(true);
    settle();
  }
  // Every line shape near the redline, and what a frame of it costs.
  {
    auto keep = cfg;
    openMenu(false);
    settle();
    for (int i = 0; i < 12; i++) {
      cfg.v[Config::index("LineShape")] = i;
      cfg.v[Config::index("Anchor")] = 0;
      cfg.v[Config::index("Incline")] = 28.284;
      receive(nullptr, {}, view("30"));
      receiveRevs(nullptr, {}, view(i % 2 ? "630006800" : "550006800"));
      shoot(("shots/line" + to_string(i) + ".svg").c_str(), 1920, 1080);
    }
    d.viewport_width = 3840, d.viewport_height = 2160;
    lines = 0;
    hud(nullptr, &d);
    int calls = lines;
    auto t = chrono::steady_clock::now();
    for (int i = 0; i < 300; i++)
      hud(nullptr, &d);
    printf("4K frame with the line: %d rectangles, %.0f us\n", calls,
           chrono::duration<double, micro>(chrono::steady_clock::now() - t).count() / 300);
    assert(calls < 4000);
    cfg = keep;
    receive(nullptr, {}, view("-1"));
    receiveRevs(nullptr, {}, view("-1"));
    openMenu(true);
    settle();
  }
  // Every font, big and at 1080p, with live numbers and a name with an accent.
  {
    auto set = [&](const char *k, double v) { cfg.v[Config::index(k)] = v; };
    auto keep = cfg;
    openMenu(false);
    settle();
    set("Info", 5), set("Tracking", 4), set("UnitSize", 58), set("UnitX", 205), set("UnitY", 61);
    set("ContextSize", 16), set("InfoColor", 0xff69b4), set("Anchor", 0);
    auto drive = [&] { // samples go stale after a second
      receiveNames(nullptr, {}, view("\"Ocean Dr\\nVice-Dale County\\nVapid\\nVapid Dominator GT\\nCaf\\u00e9 Racer 98\""));
      receive(nullptr, {}, view("83.3"));
      receiveRevs(nullptr, {}, view("480006800"));
    };
    assert(size(faces) == 10 && schema[Config::index("Font")].hi == 9);
    size_t most = 0;
    for (int f = 0; f < 10; f++) {
      set("Font", f);
      drive();
      shoot(("shots/font" + to_string(f) + ".svg").c_str(), 1920, 1080);
      if (f)
        assert(type.items.size() >= 7 && type.canvases() >= 3);
      for (auto &i : type.items)
        assert(!i.second.failed);
      most = max(most, type.canvases());
    }
    printf("font canvases at most %zu\n", most);
    assert(most <= 4); // speed, RPM, the rest and the menu
    // Every font at every size, with canvases, with none left, and with one left: always the
    // chosen letters, and the same ones.
    {
      auto draw = d.draw_canvas;
      auto make = d.create_canvas;
      auto fill = d.update_canvas;
      static int fills, allowed;
      auto rect = d.draw_rect;
      static auto blend = [](int x, int y, float a) { // glows of two words may overlap
        auto &p = pixels[{x, y}];
        p += a * (1 - p);
      };
      d.draw_rect = [](void *, float x, float y, float w, float h, float, float, float, float a, float) {
        for (int j = 0; j < h; j++)
          for (int i = 0; i < w; i++)
            blend(int(x) + i, int(y) + j, a);
      };
      d.draw_canvas = [](void *, uint32_t id, float x, float y, float, float, float r, float, float, float a) {
        if (!canvases.count(id))
          return 0;
        auto &[w, h, px] = canvases[id];
        for (int i = 0; i < w * h; i++)
          if (px[i * 4 + 3])
            blend(int(x) + i % w, int(y) + i / w, px[i * 4 + 3] / 255.f * a);
        return 1;
      };
      static decltype(d.update_canvas) realFill;
      realFill = fill;
      d.update_canvas = [](void *c, uint32_t id, const uint8_t *p, size_t n, uint32_t s) {
        fills += id != UINT32_MAX;
        return realFill(c, id, p, n, s);
      };
      static decltype(d.create_canvas) realMake;
      realMake = make;
      d.create_canvas = [](void *c, uint32_t w, uint32_t h) { return allowed-- > 0 ? realMake(c, w, h) : 0u; };
      auto look = [&](int room, int speed, double size) {
        for (auto &w : type.words)
          w.slate.close(&d), w.slate.again = {}, w.shown.clear(), w.filled = false;
        allowed = room, pixels.clear();
        type.sweep(&d);
        Canvas c{&d, 60, 40, size, 1};
        type.full = 1;
        c.use(V(SpeedFont)), type.begin(Type::Speed), c.digits(speed, 207);
        type.begin(Type::Rpm), c.use(V(RpmFont)), c.text(230, 131, "RPM", 16, 0xffffff, 2), c.number("4800", 190, 128, 9, 0, 0, 0xffffff);
        type.begin(Type::Other), c.use(V(UnitFont)), c.text(212, 60, "MPH", 40, 0xffffff), c.use(V(InfoFont)), c.text(30, 131, "Ocean Dr", 14, 0xffffff);
        for (int g : {Type::Speed, Type::Rpm, Type::Other})
          type.show(&d, g);
        return pixels;
      };
      int looks = 0;
      for (int f = 1; f < 10; f++)
        for (double size : {.8, 1., 1.25, 1.7, 2.3}) {
          set("Font", f);
          const auto all = look(16, 128, size), none = look(0, 128, size), one = look(1, 128, size);
          assert(all.size() > 1000);
          for (auto *other : {&none, &one})
            for (auto &[at, a] : all)
              if (auto on = other->find(at); on == other->end() ? a > .04 : abs(on->second - a) > .04)
                fprintf(stderr, "font %d size %.2f: %d %d is %.3f, not %.3f\n", f, size, at.first, at.second, on == other->end() ? 0 : on->second, a), abort();
          const auto next = look(16, 129, size);
          assert(next != all); // a number that changes does change
          for (auto &i : type.items)
            assert(!i.second.failed);
          looks++;
        }
      d.draw_rect = rect, d.draw_canvas = draw;
      // The digits are ready before they are needed, however long that takes.
      for (int n = 2; n < 20; n++) { // with canvases and without
        const int f = n / 2;
        allowed = n % 2 ? 0 : 16;
        for (auto &w : type.words)
          w.slate.close(&d), w.slate.again = {}, w.filled = false;
        set("Font", f), set("SpeedSize", 80);
        for (int i = 0; i < 13; i++)
          drive(), hud(nullptr, &d);
        const int made = type.count;
        double worst = 0, sum = 0;
        for (int v = 0; v < 60; v++) {
          drive(), receive(nullptr, {}, view(to_string(v * 1.7).c_str()));
          const auto t = chrono::steady_clock::now();
          hud(nullptr, &d);
          const double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t).count();
          worst = max(worst, ms), sum += ms / 60;
        }
        printf("font %d%s: %d letters made while the speed changes, slowest frame %.1f ms, mean %.2f\n", f, n % 2 ? " no canvas" : "", (type.count - made) / 2, worst, sum);
        fflush(stdout);
        assert(type.count == made);
      }
      // Nothing is sent again while nothing changes, and other fonts give their canvas back.
      allowed = 16;
      for (auto &w : type.words)
        w.slate.again = {};
      set("Font", 3);
      for (int i = 0; i < 3; i++)
        drive(), hud(nullptr, &d);
      Sleep(400);
      for (int i = 0; i < 30; i++)
        drive(), hud(nullptr, &d), Sleep(5);
      fills = 0;
      for (int i = 0; i < 20; i++)
        drive(), hud(nullptr, &d), Sleep(5);
      printf("Fonts the same with and without canvases: %d looks; %d uploads while nothing changes, %zu canvases\n", looks, fills, type.canvases());
      fflush(stdout);
      assert(!fills && type.canvases() <= 3);
      set("Font", 0);
      for (int i = 0; i < 310; i++)
        drive(), hud(nullptr, &d);
      assert(!type.canvases());
      d.draw_canvas = draw, d.create_canvas = make, d.update_canvas = fill;
    }
    // Too many leftovers are dropped, in the host as well.
    for (int i = 0; i < 130; i++) {
      drive();
      set("SpeedSize", 30 + i % 80), set("RpmSize", 8 + i % 14);
      hud(nullptr, &d);
    }
    assert(type.items.size() < 260 && canvases.size() <= type.canvases() + 2);
    cfg = keep;
    receive(nullptr, {}, view("-1"));
    receiveRevs(nullptr, {}, view("-1"));
    openMenu(true);
    settle();
  }
  {
    auto keep = cfg;
    cfg.v[Config::index("LineShape")] = FirstPattern + Bursts, cfg.v[Config::index("BumpHeight")] = 12, cfg.v[Config::index("Streaks")] = .8;
    focusOn("PatternLength");
    shoot("shots/pattern-menu.svg", 1920, 1080);
    cfg.v[Config::index("FlowBy")] = 4;
    focusOn("FlowReverse");
    shoot("shots/flow-menu.svg", 1920, 1080);
    focusOn("ShiftSlam");
    shoot("shots/shift-menu.svg", 1920, 1080);
    cfg = keep;
  }
  {
    auto keep = cfg;
    cfg.v[Config::index("Backing")] = 1, cfg.v[Config::index("BackingReach")] = 16, cfg.v[Config::index("BackingFuel")] = 0;
    focusOn("BackingReach");
    shoot("shots/backing-menu.svg", 1920, 1080);
    {
      auto keep = cfg;
      cfg.v[Config::index("Bar")] = 1, cfg.v[Config::index("ColorMove")] = ColorCycle, cfg.v[Config::index("ColorWild")] = 1;
      focusOn("EqualizerForce"), radio::tap::tried = radio::tap::hooked = true;
      shoot("shots/equalizer-menu.svg", 1920, 1080);
      radio::tap::tried = radio::tap::hooked = false, cfg = keep;
    }
    focusOn("UnitAttach");
    shoot("shots/position-menu.svg", 1920, 1080);
    cfg.v[Config::index("UnitAttach")] = 1;
    focusOn("UnitCorner");
    shoot("shots/attach-menu.svg", 1920, 1080);
    cfg.v[Config::index("UnitAttach")] = 0, openSection[Position] = -1, focusRow = 0;
    shoot("shots/categories.svg", 1920, 1080);
    focusOn("BackingBar");
    shoot("shots/backing-elements.svg", 1920, 1080);
    cfg = keep;
  }
  setTab(IconTab);
  shoot("shots/icons-menu.svg", 1920, 1080);
  setTab(Effects);
  shoot("shots/effects-720.svg", 1280, 720);
  {
    auto keep = cfg;
    cfg.v[Config::index("LineShape")] = EngineRumble, cfg.v[Config::index("BumpHeight")] = 12;
    focusOn("LineShape");
    shoot("shots/sound.svg", 1920, 1080);
    cfg = keep;
  }

  }
  if (part == 's') {
    openMenu(false);
    settle();
    fs::remove(file);
    puts("Passed screens");
    return 0;
  }

  // Menu: mouse, in panel units.
  auto click = [&](double x, double y) {
    fakeMouse = {x, y, 0, true, true, true};
    hud(nullptr, &d);
  };
  // tools/ puts its code for pictures here
  setTab(General);
  shoot(nullptr, 1920, 1080);
  click(SheetW - Pad - 20, RowsTop + 24);
  assert(!V(Enabled));
  click(SheetW - Pad - 20, RowsTop + 24);
  assert(V(Enabled));
  click(Pad + (SheetW - 2 * Pad) / TabCount * 1.5, 118);
  assert(tab == Layout);
  fakeMouse = {};
  shoot(nullptr, 1920, 1080);
  double x0 = SheetW - Pad - 92 - TrackW, y1 = RowsTop + 24; // the first row, Size
  click(x0, y1);
  fakeMouse.click = false;
  fakeMouse.x = x0 + TrackW * 2; // drag past the end
  hud(nullptr, &d);
  assert(V(Scale) == 3);
  fakeMouse = {};
  hud(nullptr, &d);
  assert(dragging < 0);
  fakeMouse = {-50, 300, 0, true, true, true}; // outside the panel
  auto same = cfg;
  hud(nullptr, &d);
  assert(!memcmp(&same, &cfg, sizeof cfg));
  fakeMouse = {};
  d.size = offsetof(vise_draw_api_v1, draw_rect_gradient); // older hosts
  for (int t = 0; t < TabCount; t++) {
    setTab(t);
    shoot(nullptr, 1920, 1080);
  }
  openMenu(false);
  clockNow += 1;
  settle();
  fs::remove(file);
  puts("Passed");
}
