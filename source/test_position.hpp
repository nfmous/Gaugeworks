// Every mover moves its own element, by just that much, and nothing else: as drawn by VISE
// and as handed to the game. Included by test.cpp.
// which: 1 overlay, 2 the game's drawing, 4 to 32 attached, a quarter of the fonts each; each may run in a process of its own.
// quarter: only every fourth mover, from that one on.
void testPosition(int which, int quarter = -1) {
  vise_draw_api_v1 d{};
  d.size = sizeof d, d.viewport_width = 3840, d.viewport_height = 2160;
  d.draw_text_px = [](auto...) {};
  d.measure_text_px = [](void *, vise_str_view_t v, float px, int32_t, float *w, float *h) { *w = float(gdiWidth({v.data, v.len}, px, 0)), *h = px; };
  static vector<array<double, 4>> put; // left, top, width, height
  static float faint = .05f;           // what is less solid does not count
  auto keep = cfg;
  const Motion was = motion;
  auto set = [&](const char *n, double v) { cfg.v[Config::index(n)] = v; };
  vise_draw_api_v1 e = d;
  e.create_canvas = [](void *, uint32_t, uint32_t) { return uint32_t(0); }; // all in pieces
  e.draw_rect = [](void *, float x, float y, float w, float h, float, float, float, float a, float) { if (a > faint) put.push_back({x, y, w, h}); }; // fainter ones run on into others
  e.draw_line = [](void *, float x, float y, float u, float v, float, float, float, float a, float) { put.push_back({x, y, double(u) - x, double(v) - y}); };
  auto look = [&] {
    cfg = {};
    set("LineShape", 0), set("Pulse", 0), set("Info", 1), set("EngineIcon", 2), set("FuelLabel", 1), set("FuelStyle", 1), set("Numeric", 1), set("Arrow", 1);
    set("Font", 3), set("Shadow", 0), set("Glow", 0), set("Flicker", 0), set("Erratic", 0), set("Sparks", 0), set("BrakeX", 60); // well apart: where pictures touch, their pieces run on into each other
    set("BrakeY", 1), set("BrakeSpot", 2), set("StartUp", 0);
    set("GearNumber", 1), set("GearStick", 1), set("GearFrame", 1), set("GearX", 60), set("GearY", 80), set("StickX", -30), set("GearFlash", 0);
  };
  Sample s;
  s.id = 71, s.speed = 20, s.rpm = 6700, s.limit = 6800, s.norm = .985, s.running = 1, s.health = .5, s.fuel = .4, s.brake = s.arrow = true, s.slot = 3, s.slots = 6;
  strcpy_s(s.label, "Ocean Dr");
  auto drawn = [&](bool game) {
    motion = {};
    double f = 0;
    for (int i = 0; i < 200; i++)
      f = motion.update(s, .02);
    if (!game) {
      put.clear();
      Canvas{&e, 1000, 1000, 2, 1}.paint(s, f);
      return put;
    }
    Sheet &own = sheet;
    vector<array<double, 4>> out;
    for (int i = 0; i < 60; i++) { // the first ones make the letters
      own.begin(3840, 2160);
      Canvas c{own.calls(&e), 1000, 1000, 2, 1};
      c.under = &own, c.type = &lowerType;
      c.paint(s, f);
    }
    for (auto &p : own.list)
      out.push_back({p.x * 3840., p.y * 2160., p.w * 3840., p.h * 2160.});
    return out;
  };
  struct Mover {
    const char *name;
    double by;
  };
  int moved[2]{};
  for (bool game : {false, true}) {
    if (!(which & (game ? 2 : 1)))
      continue;
    look();
    const auto usual = drawn(game);
    assert(usual.size() > 20);
    int nth = 0;
    for (Mover m : {Mover{"SpeedX", 13}, {"SpeedY", -17}, {"UnitX", 9}, {"UnitX", 90}, {"UnitY", 60}, {"UnitY", 11}, {"RpmX", 21}, {"RpmX", -14}, {"RpmY", 19}, {"InfoX", 12}, {"InfoY", 33}, {"BarX", -15},
                    {"BarY", 40}, {"ArrowX", 25}, {"ArrowY", -90}, {"FuelX", 7}, {"FuelY", -8}, {"FuelLabelX", 6}, {"FuelLabelY", 5}, {"IconX", 5}, {"IconY", -9}, {"BrakeX", 14}, {"BrakeY", 15}, {"GearX", 16}, {"GearY", 18}, {"StickX", -20}, {"StickY", 22}}) {
      if (quarter >= 0 && nth++ % 4 != quarter)
        continue;
      look();
      auto before = usual;
      const string_view name = m.name;
      if (name == "ArrowX") // from where it is clear of the line
        assert(V(ArrowX) == 12);
      set(m.name, cfg.v[Config::index(m.name)] + m.by);
      const bool across = name.back() == 'X', far_ = m.by == 60; // that one from below the digits on
      if (far_)
        set("UnitY", 130), before = drawn(game), set("UnitY", 190);
      auto after = drawn(game);
      const double dx = across ? m.by * 2 : 0, dy = across ? 0 : m.by * 2;
      int gone = 0;
      assert(after.size() == before.size());
      // Each piece is where it was, or that much further. Those at the back first, so that one
      // that takes the place of another is told apart from it.
      auto along = [&](const array<double, 4> &p) { return p[!across] * (m.by > 0 ? 1 : -1); };
      auto pieces = before;
      stable_sort(pieces.begin(), pieces.end(), [&](auto &a, auto &b) { return along(a) < along(b); });
      map<array<long long, 4>, int> there;
      auto key = [](double x, double y, double w, double h) { return array<long long, 4>{llround(x * 8), llround(y * 8), llround(w * 8), llround(h * 8)}; };
      for (auto &p : after)
        there[key(p[0], p[1], p[2], p[3])]++;
      for (auto &p : pieces) {
        auto take = [&](double x, double y) {
          const auto k = key(x, y, p[2], p[3]);
          for (int i = 0; i < 81; i++) { // rounding may put it one next to that
            auto n = there.find({k[0] + i % 3 - 1, k[1] + i / 3 % 3 - 1, k[2] + i / 9 % 3 - 1, k[3] + i / 27 - 1});
            if (n != there.end() && n->second > 0)
              return n->second--, true;
          }
          return false;
        };
        if (take(p[0], p[1]))
          continue;
        if (!take(p[0] + dx, p[1] + dy))
          printf("%s %g, %s: a piece at %.2f %.2f %.2f %.2f is lost\n", m.name, m.by, game ? "game" : "overlay", p[0], p[1], p[2], p[3]), fflush(stdout), assert(false);
        gone++;
      }
      if (!gone || gone == int(before.size()))
        printf("%s, %s: %d of %zu pieces moved\n", m.name, game ? "game" : "overlay", gone, before.size()), fflush(stdout);
      assert(gone && gone < int(before.size()));
      moved[game]++;
    }
  }
  // Attached: right at the corner asked for, in every font and with any number of digits,
  // never over the digits, and along with the number when that moves.
  static vector<uint8_t> inked(1600 * 900);
  int touching = 0;
  auto box = [&](bool unit, double kmh) {
    auto all = cfg;
    set("Bar", 0), set("Numeric", 0), set("Info", 0), set("EngineIcon", 0), set("FuelIcon", 0), set("BrakeIcon", 0), set("Arrow", 0);
    Canvas c{&e, 1000, 1000, 2, 1};
    motion = {}, motion.shown = int(kmh);
    Sample q = s;
    put.clear();
    c.paint(q, -1);
    const auto both = put;
    set("UnitSize", 8), set("UnitGapX", 300), set("UnitGapY", -300); // away with it: what is left is the number
    put.clear();
    Canvas{&e, 1000, 1000, 2, 1}.paint(q, -1);
    array<double, 4> r{1e9, 1e9, -1e9, -1e9};
    fill(inked.begin(), inked.end(), 0), touching = 0;
    auto cover = [&](const array<double, 4> &p, auto f) {
      for (int y = max(0, int(p[1]) - 600); y < min(900, int(p[1] + p[3]) - 600); y++)
        for (int x = max(0, int(p[0]) - 600); x < min(1600, int(p[0] + p[2]) - 600); x++)
          f(inked[size_t(y) * 1600 + x]);
    };
    const std::set<array<double, 4>> digits(put.begin(), put.end());
    for (auto &p : put)
      cover(p, [](uint8_t &c) { c = 1; });
    for (auto &p : both) {
      const bool number = digits.count(p);
      if (!number)
        cover(p, [&](uint8_t &c) { touching += c; });
      if (number != unit)
        r = {min({r[0], p[0], p[0] + p[2]}), min({r[1], p[1], p[1] + p[3]}), max({r[2], p[0], p[0] + p[2]}), max({r[3], p[1], p[1] + p[3]})};
    }
    cfg = all;
    return r;
  };
  int attached = 0;
  faint = .5f; // the ink itself
  for (int font = 1; font < faceCount; font++) // the first one is the host's own text, not pieces
    for (int digits : {0, 1 + (font + 3) % faceCount})
      if (which & 4 << font % 4)
      for (int corner = 0; corner < 4; corner++)
        for (int n : {58, 188, 1204}) {
          look(), set("Font", font), set("SpeedFont", digits), set("Italic", n % 2), set("UnitAttach", 1), set("UnitCorner", corner), set("UnitSize", 33);
          const auto a = box(false, n), b = box(true, n);
          const int touch = touching;
          const bool top = corner < 2, right = corner % 2;
          assert(a[2] > a[0] && b[2] > b[0]);
          const double gap = right ? b[0] - a[2] : a[0] - b[2];
          const double off = top ? b[1] - a[1] : a[3] - b[3];
          if (touch || gap < -36 || gap > 110 || abs(off) > 24) // letters and digits lean, each their own way
            printf("Attached: font %d digits %d corner %d number %d: %.1f beside, %.1f off, %d pixels touch\n", font, digits, corner, n, gap, off, touch), fflush(stdout), assert(false);
          attached++;
          if (corner != 3 || n != 58)
            continue;
          set("SpeedX", 20), set("SpeedY", -10);
          const auto c = box(true, n);
          assert(abs(c[0] - b[0] - 40) < 1.1 && abs(c[1] - b[1] + 20) < 1.1);
        }
  faint = .05f;
  printf("Position: %d movers on the overlay, %d in the game's own drawing, %d attached looks\n", moved[0], moved[1], attached);
  sheet.reset(), lowerType.items.clear(), sheet.drawn = 0, sheet.clear();
  cfg = keep, motion = was;
}
