// Aircraft and boats: knots, altitude in place of the RPM line, settings of their own, and
// how those are kept in the file. Included by test.cpp.
void testCraft() {
  const auto keepFile = file;
  const Document keep = gathered();
  file = "test-craft-" + to_string(GetCurrentProcessId()) + ".ini";
  fs::remove(file);
  auto at = [](const char *n) { return Config::index(n); };
  auto fresh = [&] {
    looks = {}, cfg = {}, riding = Cars;
    cfg.v[at("CheckForUpdates")] = 0;
  };
  // Speed: true in the air and on the water, the cars' curves only for cars.
  fresh();
  const double ms = 77.1666; // 150 knots
  riding = Boats;
  assert(unitName() == string("KNOTS") && speed(ms) == 150);
  riding = Aircraft;
  assert(unitName() == string("MPH") && speed(ms) == 173);
  V(Units) = 1;
  assert(unitName() == string("KM/H") && speed(ms) == 278);
  V(AirUnits) = 3;
  assert(speed(ms) == 150);
  riding = Cars;
  assert(unitName() == string("KM/H") && speed(ms) > 278);

  // The file: nothing extra until there is a look of its own, and then all of it.
  fresh();
  V(Scale) = 1.5;
  assert(save(gathered()));
  auto text = [&] { ifstream f(file); stringstream s; s << f.rdbuf(); return s.str(); };
  assert(text().find("[Aircraft") == string::npos && text().find("[Other]") != string::npos);
  V(AirOwn) = 1;
  wear(Aircraft); // a copy at first
  assert(V(Scale) == 1.5 && V(AirOwn) == 1);
  V(Scale) = .75, V(SpeedColor) = 0x112233, V(MenuKey) = 118; // the last one is for all
  wear(Cars);
  assert(V(Scale) == 1.5 && V(MenuKey) == 118);
  wear(Aircraft);
  assert(V(Scale) == .75 && usual(at("Scale")) == 1.5 && usual(at("MenuKey")) == 117);
  assert(save(gathered())); // while it is worn
  assert(text().find("[Aircraft Layout]") != string::npos && text().find("[Boats") == string::npos);
  const auto once = text();
  auto doc = readIni();
  assert(doc.ok && doc.extra.empty() && doc.has[Aircraft] && !doc.has[Boats]);
  assert(doc.config.v[at("Scale")] == 1.5 && doc.own[Aircraft].v[at("Scale")] == .75 && doc.own[Aircraft].v[at("SpeedColor")] == 0x112233);
  looks = {}, cfg = {};
  apply(doc);
  assert(looks.worn == Cars && V(Scale) == 1.5 && V(MenuKey) == 118);
  wear(Aircraft);
  assert(V(Scale) == .75 && V(SpeedColor) == 0x112233);
  assert(save(gathered()) && text() == once); // the same again
  Config cars = doc.config;
  cars.v[at("Scale")] = 2;
  assert(save(cars)); // the one-look way leaves the aircraft alone
  assert(readIni().config.v[at("Scale")] == 2 && readIni().own[Aircraft].v[at("Scale")] == .75);
  apply(readIni()); // reloaded while it is worn
  assert(looks.worn == Aircraft && V(Scale) == .75);
  { // written by hand: only what differs, and an unknown line stays
    ofstream f(file);
    f << "[Layout]\nScale = 1.25\n[Other]\nBoatOwn = 1\n[Boats Layout]\nX = 40\nWhat = 1\n[Boats General]\nMenuKey = 119\n";
  }
  doc = readIni();
  assert(doc.has[Boats] && doc.own[Boats].v[at("X")] == 40 && doc.own[Boats].v[at("Scale")] == 1.25 && doc.config.v[at("X")] == 0);
  assert(doc.extra.find("What") != string::npos && doc.config.v[at("MenuKey")] == 117);

  // What gets on the screen.
  static vector<string> words;
  static int lines;
  vise_draw_api_v1 d{};
  d.size = offsetof(vise_draw_api_v1, draw_text_px), d.viewport_width = 1920, d.viewport_height = 1080;
  d.draw_rect = [](auto...) { lines++; };
  d.draw_line = [](auto...) { lines++; };
  d.draw_rect_outline = [](auto...) {};
  d.measure_text = [](void *, vise_str_view_t v, float s, float *w, float *h) { *w = float(v.len) * 8 * s, *h = 16 * s; };
  d.draw_text = [](void *, float, float, vise_str_view_t v, auto...) { words.push_back({v.data, v.len}); };
  auto look = [&](const char *craft, const char *mps = "40") {
    for (int i = 0; i < 90; i++) {
      words.clear(), lines = 0;
      receiveCraft(nullptr, {}, view(craft));
      receive(nullptr, {}, view(mps));
      receiveRevs(nullptr, {}, view("400006500"));
      hud(nullptr, &d);
      Sleep(1);
    }
    string all;
    for (auto &w : words)
      all += w + (w.size() > 1 ? "|" : "");
    return all;
  };
  auto has = [](const string &all, const char *part) { return all.find(part) != string::npos; };
  fresh();
  menu = false, preview = true;
  V(StartUp) = 0, V(MakeRoom) = 0;
  auto seen = look("\"0\"");
  const auto lineShown = [&](const char *craft) { // does it make a difference to turn it off?
    look(craft);
    const int with = lines;
    V(Bar) = 0, look(craft), V(Bar) = 1;
    return lines != with;
  };
  assert(lineShown("\"0\"") && lineShown("\"2\"") && !lineShown("\"1 304.8 12.4\""));
  assert(has(seen, "RPM") && has(seen, "MPH") && !has(seen, " FT"));
  seen = look("\"1 304.8 12.4\"");
  assert(has(seen, "1000 FT") && !has(seen, "RPM") && has(seen, "MPH"));
  V(AltFrom) = V(AltUnits) = 1;
  assert(has(look("\"1 304.8 12.4\""), "12 M"));
  V(Numeric) = 0;
  assert(has(look("\"1 304.8 12.4\""), "12 M")); // it is a switch of its own
  V(Numeric) = 1;
  seen = look("\"1 1000000000.0 1000000000.0\""); // not known: nothing, and no RPM either
  assert(!has(seen, " M|") && !has(seen, "RPM"));
  V(AirAltitude) = 0;
  assert(has(look("\"1 304.8 12.4\""), "RPM"));
  V(AirAltitude) = 1;
  seen = look("\"2\"");
  assert(has(seen, "KNOTS") && has(seen, "RPM") && !has(seen, "MPH"));

  // Up and down: the blinks a second, and which warning.
  auto fly = [&](double up, bool plane, bool words = true) {
    Climb c;
    int blinks = 0;
    bool lit = false;
    for (int i = 0; i < 1000; i++) {
      c.update(up, plane, .01, 25, 25, words);
      blinks += c.lit() && !lit, lit = c.lit();
    }
    return array<int, 3>{c.way, c.warn, blinks};
  };
  assert(fly(0, true)[0] == 0 && fly(1, true)[0] == 0 && fly(NAN, true)[0] == 0 && !fly(-1, true)[2]);
  int faster = 0;
  for (double v : {2., 6., 12., 18., 24.}) {
    const auto down = fly(-v, true), up = fly(v, true);
    assert(down[0] == -1 && up[0] == 1 && !down[1] && !up[1] && down[2] == up[2] && down[2] > faster);
    faster = down[2];
  }
  assert(fly(-25, true)[1] && fly(-40, false)[1] && fly(25, true)[1] && !fly(60, false)[1] && !fly(-60, true, false)[1]);
  assert(fly(-300, true)[2] <= 31); // three a second at the most, and the one it begins with
  Climb edge; // no flutter around the limit
  edge.update(-26, true, .01, 25, 25, true), edge.update(-23, true, .01, 25, 25, true);
  assert(edge.warn);
  edge.update(-20, true, .01, 25, 25, true);
  assert(!edge.warn);
  // And on the screen, blinking.
  auto during = [&](const char *craft) {
    string all;
    int with = 0;
    for (int i = 0; i < 60; i++) {
      words.clear();
      receiveCraft(nullptr, {}, view(craft)), receive(nullptr, {}, view("40"));
      hud(nullptr, &d);
      Sleep(5);
      bool now = false;
      for (auto &w : words)
        if (w == "PULL UP" || w == "STALL")
          all = w, now = true;
      with += now;
    }
    assert(all.empty() || with < 60);
    return all;
  };
  assert(during("\"1 300 300 -30.00 1\"") == "PULL UP" && during("\"1 300 300 -30.00 0\"") == "PULL UP");
  assert(during("\"1 300 300 30.00 1\"") == "STALL" && during("\"1 300 300 30.00 0\"").empty() && during("\"1 300 300 -9.00 1\"").empty());
  assert(during("\"1 300 300 1000000000.00 1\"").empty() && during("\"2 300 300 -30 1\"").empty() && during("\"0\"").empty());
  { // its movers move it, the arrow and the words
    vise_draw_api_v1 e = d;
    static vector<array<float, 2>> put;
    e.draw_rect = [](void *, float x, float y, auto...) { put.push_back({x, y}); };
    e.draw_text = [](void *, float x, float y, auto...) { put.push_back({x, y}); };
    auto draw = [&](bool warn) {
      put.clear(), riding = Aircraft, motion = {}, motion.climbing.way = -1, motion.climbing.warn = warn;
      Canvas c{&e, 600, 600, 2, 1};
      c.climb(), c.showPictures();
      return put;
    };
    for (bool warn : {false, true}) {
      const auto before = draw(warn);
      V(TrendX) = 15, V(TrendY) = -20;
      const auto after = draw(warn);
      V(TrendX) = V(TrendY) = 0;
      assert(!before.empty() && before.size() == after.size());
      for (size_t i = 0; i < before.size(); i++)
        assert(abs(after[i][0] - before[i][0] - 30) < .01 && abs(after[i][1] - before[i][1] + 40) < .01);
    }
  }

  // Getting in puts on the right settings, and getting out the old ones.
  V(AirOwn) = 1, looks.set[Aircraft] = cfg, looks.made[Aircraft] = true;
  looks.set[Aircraft].v[at("Scale")] = .75;
  look("\"1 100 100\"");
  assert(looks.worn == Aircraft && V(Scale) == .75);
  look("\"2\"");
  assert(looks.worn == Cars && V(Scale) == 1);
  receiveCraft(nullptr, {}, view("\"9\"")), hud(nullptr, &d); // nonsense changes nothing
  assert(looks.worn == Cars && riding == Boats);

  // The menu: past the last tab come the settings of the aircraft, and round again.
  openMenu(true);
  setTab(Other);
  assert(rowsOf(Other).size() == 5);
  setTab(tab + 1);
  assert(looks.worn == Aircraft && tab == General);
  look("\"0\"");
  assert(looks.worn == Aircraft && riding == Aircraft); // still, though it is a car
  for (int t = 0; t < TabCount; t++)
    assert(!rowsOf(t).empty());
  assert(rowsOf(Other).size() == 2 && rowsOf(Other)[0].m->section == string("Aircraft") && rowsOf(Other)[1].m->section == string("Climb arrow"));
  for (auto &row : rowsOf(General))
    assert(string_view(row.m->name) != "MenuKey" && string_view(row.m->name) != "Units");
  assign(at("Scale"), 1.4);
  confirming = 2, confirmUntil = clockNow + 9;
  reset(2);
  assert(V(Scale) == 1 && looks.worn == Aircraft && V(AirOwn)); // as for the cars again
  setTab(tab - 1);
  assert(looks.worn == Cars && tab == Other);
  // Everything: away with the look of its own.
  confirming = 2, confirmUntil = clockNow + 9;
  reset(2);
  assert(!V(AirOwn) && !looks.made[Aircraft]);
  // Its switch copies the cars.
  assign(at("Scale"), 1.7);
  for (auto &m : meta)
    if (string_view(m.name) == "BoatOwn")
      adjust(m, 1);
  assert(V(BoatOwn) && looks.made[Boats] && looks.set[Boats].v[at("Scale")] == V(Scale) && V(Scale) > 1.6 && nextLook(1) == Boats && nextLook(-1) == Boats);
  openMenu(false);
  receive(nullptr, {}, view("-1")), receiveCraft(nullptr, {}, view("\"0\""));
  if (job.valid())
    job.wait(), pump();
  dirty = false;
  fs::remove(file);
  file = keepFile, looks = {}, apply(keep), riding = Cars, motion = {}, setTab(General);
  puts("Craft: units, altitude, climb, own settings");
}
