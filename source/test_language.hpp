// The menu in other languages: nothing left in English, everything fits, one canvas and only while it
// is needed, and English when it is not possible. Included by test.cpp.
void testLanguage() {
  const auto keepFile = file;
  const auto keepMouse = mouseSource;
  const Document keep = gathered();
  file = "test-language-" + to_string(GetCurrentProcessId()) + ".ini";
  fs::remove(file);
  auto at = [](const char *n) { return Config::index(n); };
  looks = {}, cfg = {}, riding = Cars;
  cfg.v[at("CheckForUpdates")] = 0;
  assert(!V(Language)); // English unless the player says otherwise

  // Every text of the settings has its translation, with letters that can be drawn.
  assert(han.hasFont());
  auto needs = [](const string &s) {
    int run = 0, most = 0;
    for (char c : s)
      run = c >= 'a' && c <= 'z' ? run + 1 : 0, most = max(most, run);
    return most > 1;
  };
  int texts = 0;
  auto check = [&](const string &s) {
    texts++;
    for (int t = 1; t < tongueCount; t++)
      if (needs(s) && !inTongue(t, s))
        fprintf(stderr, "no %s for: %s\n", tongues[t].name, s.c_str()), abort();
  };
  for (auto &t : tabNames)
    check(t);
  for (auto &c : craftNames)
    check(c);
  for (auto &m : meta) {
    check(m.section), check(m.inner), check(m.label), check(m.about);
    stringstream options(string_view(m.name) == "Language" ? "" : m.options); // those are in themselves
    for (string o; getline(options, o, '|');)
      check(o);
  }
  {
    ifstream in("menu.hpp"); // and those written in the menu's own code
    const string code((istreambuf_iterator<char>(in)), {});
    int found = 0;
    for (size_t i = 0; (i = code.find("L(\"", i)) != string::npos; i += 3)
      if (i && !isalnum((unsigned char)code[i - 1]) && code[i - 1] != '_')
        check(code.substr(i + 3, code.find('"', i + 3) - i - 3)), found++;
    assert(found > 10);
  }
  for (int t = 1; t < tongueCount; t++) {
    vector<Phrase> every(tongues[t].phrases, tongues[t].phrasesEnd);
    every.insert(every.end(), tongues[t].spoken, tongues[t].spokenEnd);
    assert(every.size() == size(chinesePhrases) + size(chineseSpoken));
    for (auto &p : every) {
    const wstring w = widen(p.said);
    if (t != Chinese) // what VISE's own text has
      for (wchar_t c : w)
        assert(c >= 0x20 && c <= 0x17F || c >= 0x2000 && c <= 0x206F);
    vector<WORD> glyphs(w.size());
    HFONT f = Han::open(han.family, 20, 0);
    auto old = SelectObject(Han::paper(), f);
    GetGlyphIndicesW(Han::paper(), w.data(), int(w.size()), glyphs.data(), GGI_MARK_NONEXISTING_GLYPHS);
    SelectObject(Han::paper(), old), DeleteObject(f);
    for (WORD g : glyphs)
      assert(g != 0xffff);
    auto count = [](string_view s) { int n = 0; for (size_t i = 0; (i = s.find("%s", i)) != string::npos; i++) n++; return n; };
    assert(count(p.en) == count(p.said));
    }
  }

  // A screen that notes where text goes.
  struct Seen {
    double x, y, X, Y;
    string text; // empty for Chinese
  };
  static vector<Seen> seen;
  static int canvases, rects, room;
  static array<float, 4> window;
  static bool full;
  seen.clear(), canvases = rects = 0, room = 16, full = false;
  vise_draw_api_v1 d{};
  d.size = sizeof d, d.viewport_width = 1920, d.viewport_height = 1080;
  d.draw_rect = [](void *, float, float, float, float, float, float, float, float, float) { rects++; };
  d.draw_line = [](void *, float, float, float, float, float, float, float, float, float) {};
  d.draw_rect_outline = [](void *, float, float, float, float, float, float, float, float, float, float) {};
  d.draw_rect_gradient = [](void *, float, float, float, float, float, float, float, float, float, float, float, float, int32_t) {};
  d.measure_text = [](void *, vise_str_view_t v, float z, float *w, float *h) { *w = float(gdiWidth({v.data, v.len}, 16 * z, 0)), *h = 16 * z; };
  d.draw_text = [](void *, float, float, vise_str_view_t, float, float, float, float, float, int32_t) {};
  // Real VISE sizes by the line, a quarter smaller than the tests elsewhere.
  d.measure_text_px = [](void *, vise_str_view_t v, float z, int32_t weight, float *w, float *h) { *w = float(gdiWidth({v.data, v.len}, z * .752, weight)), *h = z; };
  d.draw_text_px = [](void *, float x, float y, vise_str_view_t v, float z, int32_t weight, float, float, float, float, int32_t align) {
    const string s(v.data, v.len);
    assert(!Han::in(s));
    const double w = gdiWidth(s, z * .752, weight);
    x -= float(align == 2 ? w : align ? w / 2 : 0);
    if (!s.empty())
      seen.push_back({x, y + z * .2, x + w, y + z * .85, s});
  };
  d.push_clip_rect = [](void *, float x, float y, float w, float h) { window = {x, y, w, h}; };
  d.pop_clip_rect = [](void *) {};
  d.create_canvas = [](void *, uint32_t w, uint32_t h) -> uint32_t {
    assert(w <= 1024 && h <= 1024);
    static uint32_t n = 0;
    return canvases < room ? canvases++, ++n : 0;
  };
  d.update_canvas = [](void *, uint32_t id, const uint8_t *, size_t n, uint32_t) -> int32_t { return id != UINT32_MAX && n; };
  d.destroy_canvas = [](void *, uint32_t) { canvases--; };
  d.draw_canvas = [](void *, uint32_t id, float, float, float w, float, float, float, float, float) -> int32_t {
    if (id == UINT32_MAX)
      return 0;
    if (w >= Han::Side) // ours: seen through the window
      seen.push_back({window[0], window[1] + window[3] * .25, window[0] + window[2], window[1] + window[3] * .75, ""});
    return 1;
  };
  mouseSource = [](const vise_draw_api_v1 *, double, double, double) { return Mouse{}; };
  double now = 100;
  auto draw = [&](const char *source = "Not driving", bool online = false) {
    seen.clear(), rects = 0;
    clockNow = now += 1;
    const double u = d.viewport_height / 1080;
    for (int i = 0; i < 2; i++) // twice, so that everything has come to rest
      seen.clear(), rects = 0, drawMenu(&d, u, 60, source, online, online), type.show(&d, Type::Menu); // as hud() does
  };
  auto says = [&](const char *part) { return any_of(seen.begin(), seen.end(), [&](const Seen &s) { return s.text.find(part) != string::npos; }); };

  // In English nothing changes, but for the row that says it in Chinese too, without a canvas.
  openMenu(true), setTab(General), status = "";
  for (int &s : openSection)
    s = -1;
  draw();
  assert(tongue == English && !canvases && !han.id && says("General") && says("Reset tab  (R)"));
  auto rows = rowsOf(General);
  assert(string_view(rows.back().m->name) == "Language" && !rows.back().header && apart(rows, int(rows.size()) - 1) && !apart(rows, 0));
  assert(rowAt(rows, int(rows.size()) - 1) + RowH < 1080 - 48 - 208 - 10 - 46 - RowsTop); // in view without scrolling
  assert(shown(*rows.back().m, 0) == "English" && shown(*rows.back().m, 1) == "简体中文" && shown(*rows.back().m, 2) == "Français" && shown(*rows.back().m, 3) == "Español");
  assert(upper("Réglages à côté, œil") == "RÉGLAGES À CÔTÉ, ŒIL");
  const int withRow = rects;
  setTab(Layout), draw();
  assert(withRow > rects + 100); // its letters
  setTab(General);

  // Chosen with the keyboard: Up from the first row is the last one.
  press({VK_UP, 0}), press({VK_RIGHT, 0});
  assert(V(Language) == 1);
  draw();
  assert(tongue == Chinese && canvases == 1 && !says("General") && !says("Reset"));

  // Every tab with every section and warning: no English, nothing outside, nothing over another.
  set<string> units;
  for (auto &m : meta)
    units.insert(m.unit);
  const vector<string> allowed = {"Gaugeworks", "Shift", "Home", "Esc", "Del", "Page", "Thrax"};
  set<string> faults; // each once, all of them in one run
  auto look = [&](const string &where) {
    draw(), draw();
    const double u = d.viewport_height / 1080, left = seen.empty() ? 0 : d.viewport_width;
    double from = left;
    for (auto &s : seen)
      from = min(from, s.x);
    from -= 28 * u; // the outermost text is the description's, or a hint's
    auto bad = [&](const char *what, const Seen &a, const Seen &b) {
      if (!faults.insert(what + a.text + "|" + b.text).second)
        return;
      fprintf(stderr, "%s: %s at %.0f,%.0f..%.0f (%s) and %.0f,%.0f..%.0f (%s)\n", (string(tongues[tongue].name) + " " + where).c_str(), what, a.x, a.y, a.X, a.text.c_str(), b.x, b.y, b.X, b.text.c_str());
    };
    for (size_t i = 0; i < seen.size(); i++) {
      auto &a = seen[i];
      const size_t digits = a.text.find_first_not_of("0123456789.-+");
      const string unit = digits && digits != string::npos ? a.text.substr(digits) : ""; // "36 px"
      bool fine = !needs(a.text) || units.count(unit);
      if (tongue != Chinese) { // Latin letters: is it a text that should read otherwise?
        const char *other = inTongue(tongue, a.text);
        fine = !other || a.text == other;
        for (auto p = tongues[tongue].phrases; p != tongues[tongue].phrasesEnd; p++)
          fine |= a.text == p->said;
      }
      for (auto &w : allowed)
        fine |= a.text.find(w) != string::npos;
      for (auto &f : faces)
        fine |= a.text == f.name;
      if (!fine)
        bad("still English", a, a);
      if (a.X > (24 + SheetW - Pad + 3) * u) // the sheet stands at the left
        bad("outside", a, a);
      for (size_t j = i + 1; j < seen.size(); j++)
        if (auto &b = seen[j]; a.x < b.X - 1 && b.x < a.X - 1 && a.y < b.Y && b.y < a.Y)
          bad("overlap", a, b);
    }
    assert(!han.lost && canvases == (han.id != 0) + (type.canvases() ? 1 : 0));
  };
  auto sliders = [&] { // a name does not reach its slider
    Panel p{&d, 0, 0, d.viewport_height / 1080, 1};
    for (auto &m : meta) {
      const double wide = p.width(L(m.label), 17) + (*m.inner ? 28 : *m.section ? 14 : 0) + 15;
      const double free = kindOf(m) == Slider ? 92 + TrackW + 10 : kindOf(m) == Toggle ? 52 + 8 : 0;
      if (wide + free > SheetW - 2 * Pad)
        faults.insert(m.name), fprintf(stderr, "%s: %s reaches its slider\n", tongues[tongue].name, L(m.label));
    }
  };
  int views = 0;
  for (int speaks = tongueCount - 1; speaks; speaks--) // Chinese last, which the rest goes on with
  for (double height : {1080., 2160.}) {
    d.viewport_height = float(height), d.viewport_width = float(height * 16 / 9);
    for (int &s : openSection)
      s = -1;
    cfg.v[at("Language")] = speaks;
    draw(), sliders();
    assert(tongue == speaks);
    for (const char *on : {"FadeStopped", "Backing", "UnitAttach", "GearNumber", "GearStick", "Streaks", "Arrow", "Erratic", "Sparks", "Glow", "AirOwn", "BoatOwn", "ShiftSlam"})
      cfg.v[at(on)] = 1;
    cfg.v[at("LineShape")] = FirstPattern, cfg.v[at("ColorMove")] = ColorCycle, cfg.v[at("EqualizerBy")] = 2, cfg.v[at("Info")] = 1;
    cfg.v[at("FuelIcon")] = 1, cfg.v[at("FuelStyle")] = 1, cfg.v[at("FlowBy")] = 4, cfg.v[at("GearColorBy")] = 1, cfg.v[at("Theme")] = 6;
    for (int worn = Cars; worn < Crafts; worn++) {
      wear(worn), riding = worn;
      for (int t = 0; t < TabCount; t++) {
        setTab(t);
        openSection[t] = -1, openInner = -1;
        set<int> sections{-1};
        for (auto &r : rowsOf(t))
          sections.insert(r.section);
        for (int s : sections) {
          openSection[t] = s;
          for (int inner = -1, more = 1; more--;) {
            openInner = inner;
            const int n = int(rowsOf(t).size());
            for (focusRow = 0; focusRow < n; focusRow++) {
              revealFocus = true, revealEnd = -1;
              look(string(tabNames[t]) + " " + to_string(s) + " row " + to_string(focusRow)), views++;
              if (inner < 0 && s >= 0 && focusRow < n && rowsOf(t)[focusRow].header && rowsOf(t)[focusRow].inner >= 0)
                more = 1, inner = rowsOf(t)[focusRow].inner;
              if (worn && focusRow > 2)
                break; // the same rows as for the cars
            }
          }
        }
      }
    }
    wear(Cars), riding = Cars;
  }
  for (int speaks = tongueCount - 1; speaks; speaks--) {
  cfg.v[at("Language")] = speaks;
  // The lists of fonts and colors, a key being set, a reset being confirmed.
  d.viewport_width = 1920, d.viewport_height = 1080;
  setTab(Text), pick(at("SpeedFont")), look("fonts"), unpick();
  pick(at("SpeedColor")), look("color"), unpick();
  setTab(General), binding = at("MenuKey"), look("key"), binding = -1;
  confirming = 2, confirmUntil = 1e9, look("confirm"), confirming = 0;
  status = "Saved", look("saved"), status = "";
  pad::hints = true, look("pad"), pad::hints = false;
  for (int c = Cars; c < Crafts; c++)
    wear(c), look("buttons");
  wear(Cars);

  // Descriptions take two lines at the most, in their card.
  {
    Panel p{&d, 0, 0, 1, 1};
    bool wide = false;
    for (auto &m : meta) {
      seen.clear(), han.puts.clear();
      p.wrap(Pad + 4, 21, SheetW - 2 * Pad - 8, L(m.about), 15, 0, 2);
      assert(han.puts.size() <= 2 && seen.size() <= 2);
      for (auto &q : seen)
        if (q.X > SheetW - Pad)
          fprintf(stderr, "too long, %s: %s\n", tongues[speaks].name, L(m.about)), wide = true;
      for (auto &q : han.puts)
        if (q.x + q.line->parts.back().from + q.line->parts.back().w > SheetW - Pad + 8)
          fprintf(stderr, "too long: %s\n", m.about), abort();
    }
    han.puts.clear();
    if (wide)
      faults.insert("wide");
  }
  }
  assert(faults.empty());

  // Moving through a list that was seen before needs no new picture.
  setTab(General);
  for (int turn = 0; turn < 2; turn++) {
    const int was = han.uploads;
    for (focusRow = 0; focusRow < int(rowsOf(General).size()); focusRow++)
      draw();
    focusRow = 0;
    assert(!turn || han.uploads == was);
  }

  // Resetting everything leaves the language, and the file keeps it.
  clockNow = now;
  reset(2), reset(2);
  assert(V(Language) == 1 && !V(Backing));
  assert(save(gathered()));
  cfg = {}, apply(readIni());
  assert(V(Language) == 1);
  V(AirOwn) = 1, wear(Aircraft);
  assert(V(Language) == 1);
  wear(Cars), V(AirOwn) = 0;

  // The canvas goes with the menu, and with English.
  auto shut = [&] { // it fades out first
    openMenu(false);
    for (int i = 0; i < 400; i++)
      draw();
    assert(anim.open <= 0);
  };
  shut();
  assert(!canvases && !han.id);
  openMenu(true), draw();
  assert(canvases == 1 && tongue == Chinese);
  V(Language) = 0, draw();
  assert(!canvases && tongue == English && says("General"));
  // None left: English, and it says why. Later it tries again.
  V(Language) = 1, room = 0, draw();
  assert(tongue == English && says("General") && says("No room for Chinese"));
  room = 16, draw();
  assert(tongue == English);
  han.again = {}, draw();
  assert(tongue == Chinese && canvases == 1);
  auto clip = d.push_clip_rect;
  d.push_clip_rect = nullptr, draw();
  assert(tongue == English && says("newer version of VISE"));
  d.push_clip_rect = clip;

  shut();

  // The words on the speedometer itself: in every font, in the overlay and beneath, and in
  // English as they were. The other test screen takes no Chinese as text of the host.
  {
    int face = 0;
    auto on = [&](Type &from, const string &word) { // drawn this frame, and not empty
      wstring w = widen(word);
      if (face)
        faceFor(face, w); // the LED face has no accents
      const string tail((const char *)w.data(), w.size() * sizeof(wchar_t));
      for (auto &i : from.items)
        if (i.second.used + 1 >= from.frame && i.first.size() > tail.size() && i.first.compare(i.first.size() - tail.size(), tail.size(), tail) == 0)
          return i.second.w > 0 && (i.second.ink || !i.second.inkCover.empty());
      return false;
    };
    int shownWords = 0;
    for (int zh = 0; zh < tongueCount; zh++)
      for (face = 0; face < faceCount; face++)
        for (int craft = Cars; craft < Crafts; craft++)
          for (int under = 0; under < 2; under++) {
            cfg = {}, looks = {}, riding = craft, motion = {}, seen.clear();
            V(Language) = zh, V(Font) = face, V(SpeedFont) = V(UnitFont) = V(RpmFont) = V(InfoFont) = V(TrendFont) = 0;
            V(FuelIcon) = 2, V(FuelStyle) = 1, V(FuelLabel) = 1, V(Numeric) = 1, V(StartUp) = 0;
            const bool electric = face % 2;
            motion.climbing.way = electric ? 1 : -1, motion.climbing.warn = true, motion.shown = 128;
            Sample s;
            s.id = 1, s.speed = 40, s.rpm = 4800, s.norm = .6, s.fuel = .5, s.electric = electric, s.altitude = 300, s.climb = 0;
            type.sweep(&d), lowerType.sweep(&d);
            Type &letters = under ? lowerType : type;
            Canvas c{&d, 1000, 600, 2, 1};
            if (under) {
              sheet.reset(), letters.items.clear();
              c.d = sheet.calls(&d), c.under = &sheet, c.type = &lowerType;
              sheet.begin(1920, 1080);
            }
            c.paint(s, craft == Aircraft ? -1 : .6);
            auto has = [&](const char *en) {
              if (zh == Chinese || face) { // letter by letter beneath, and for the unit
                const string word = W(en);
                bool all = true;
                if (!on(letters, word))
                  for (auto &one : Canvas::letters(word)) {
                    if (one == " ")
                      continue;
                    wstring w = widen(one);
                    faceFor(face, w);
                    all &= on(letters, one) || !face && any_of(seen.begin(), seen.end(), [&](const Seen &s) { return s.text == one; }) || on(letters, string(1, char(w[0] < 128 ? w[0] : '?')));
                  }
                return all;
              }
              return under || any_of(seen.begin(), seen.end(), [&](const Seen &s) { return s.text.find(W(en)) != string::npos; }) || !strcmp(en, unitName());
            };
            const char *unit = unitName();
            for (const char *en : {unit, craft == Aircraft ? "FT" : "RPM", electric ? "Battery" : "Fuel"}) {
              if (!strcmp(en, "RPM") && electric)
                continue; // no such number there
              if (!has(en))
                fprintf(stderr, "%s missing: language %d font %d craft %d beneath %d\n", en, zh, face, craft, under), abort();
              shownWords++;
            }
            if (craft == Aircraft)
              assert(has(electric ? "STALL" : "PULL UP"));
            // The unit ends in its frame, and the digits stay clear of it.
            c.use(V(UnitFont));
            if (zh == Chinese)
              assert(c.width(W(unit).c_str(), 10) > 0 && Han::in(W(unit)));
            else
              assert(!Han::in(W(unit)) && (zh || W(unit) == unit));
          }
    // The update notice, drawn without a canvas and at once.
    cfg = {};
    V(Language) = 1, V(CheckForUpdates) = 1;
    const int had = canvases;
    rects = 0, seen.clear();
    update::latest = "99.1", update::answered = true, update::toast = {};
    for (int i = 0; i < 60; i++)
      rects = 0, update::toast.show(&d, 1, 1 / 60.);
    assert(rects > 200 && canvases == had && han.puts.empty() && says("99.1") && !says("Get updates"));
    V(Language) = 2, rects = 0, seen.clear(), update::toast.show(&d, 1, 1 / 60.);
    assert(says("Mises à jour : ") && rects < 20);
    V(Language) = 0, rects = 0, seen.clear(), update::toast.show(&d, 1, 1 / 60.);
    assert(says("Get updates @ ") && rects < 20);
    update::toast.close(), update::answered = false, update::toast = {};
    printf("The speedometer's own words: %d found\n", shownWords);
    for (int i = 0; i < 400; i++) // its canvases go when nothing is drawn any more
      type.sweep(&d), type.show(&d, Type::Speed), type.show(&d, Type::Rpm), type.show(&d, Type::Other);
    cfg = {}, looks = {}, riding = Cars, motion = {};
    V(CheckForUpdates) = 0;
  }
  assert(!han.id && !type.canvases());
  fs::remove(file);
  file = keepFile, mouseSource = keepMouse;
  apply(keep), tongue = English, dirty = false, status = "";
  printf("Language: %d texts, %d views\n", texts, views);
}
