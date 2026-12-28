// The gear: read out of a made-up game, changed, and laid out as an H-pattern.
// Included by test.cpp.
void testGear() {
  // A game with one car (number 3) and one helicopter (number 4, no gearbox).
  static vector<uint8_t> mem(0xABBE010 - 0xABBDFE0);
  const uint64_t base = uint64_t(mem.data()) - 0xABBDFE0;
  static uint16_t index[0x20 * 6];
  static uint8_t records[0x2000], all[0x200], car[0x100];
  static float ratios[] = {-3.2f, 0.f, 3.4f, 2.1f, 1.5f, 1.1f, .9f};
  auto put = [](uint64_t at, auto v) { memcpy((void *)at, &v, sizeof v); };
  fill(begin(index), end(index), uint16_t(0xFFFF));
  index[3 * 0x20 + 0x10] = 1;
  put(base + gearbox::STRIDE, uint32_t(0x20)), put(base + gearbox::INDEX, uint64_t(index)), put(base + gearbox::RECORDS, uint64_t(all));
  put(uint64_t(all) + 0x108, uint64_t(0x400)), put(uint64_t(all) + 0x100, uint64_t(records));
  const uint64_t box = uint64_t(records) + 0x400 + 0x10;
  auto gears = [&](uint32_t now, uint32_t to, uint32_t count, uint32_t first) {
    put(box + 0xC4, now), put(box + 0xCC, to), put(box + 0xD4, count), put(box + 0xE8, first), put(box + 0x28, uint64_t(ratios));
  };
  auto number = [&](uint32_t id) { put(uint64_t(car) + 0x9C, id); };
  const auto real = gearbox::find;
  gearbox::find = [](const void *h) { return *(const uint8_t *)h ? uint64_t(car) : uint64_t(0); };
  alignas(16) uint8_t handle[16] = {1}, none[16] = {};
  gearbox::Reading r;
  number(0x40003), gears(2, 2, 7, 2);
  assert(gearbox::read(base, handle, r) && r.now == 1 && r.to == 1 && r.most == 5);
  gears(3, 4, 7, 2); // from second to third
  assert(gearbox::read(base, handle, r) && r.now == 2 && r.to == 3);
  gears(0, 0, 7, 2);
  assert(gearbox::read(base, handle, r) && r.to == -1);
  gears(1, 1, 7, 2);
  assert(gearbox::read(base, handle, r) && r.to == 0);
  assert(!gearbox::read(base, none, r)); // the car is gone
  gears(9, 2, 7, 2);
  assert(!gearbox::read(base, handle, r));
  gears(2, 2, 40, 2);
  assert(!gearbox::read(base, handle, r));
  gears(2, 2, 7, 2), number(0x40004); // a helicopter: nothing, and no crash
  assert(!gearbox::read(base, handle, r));
  number(0x80003); // not a vehicle
  assert(!gearbox::read(base, handle, r));
  // Told by the script, read on the tick, forgotten when the player gets out.
  number(0x40003), gears(4, 4, 7, 2), gearbox::ready = 1;
  gearbox::receive(nullptr, {}, view("\"01000000000000000000000000000000\""));
  gearbox::tick(base);
  assert(gearbox::now().to == 3 && gearbox::now().most == 5);
  gearbox::receive(nullptr, {}, view("\"\""));
  assert(gearbox::now().to == NoGear);
  gearbox::tick(base);
  assert(gearbox::now().to == NoGear);
  gearbox::receive(nullptr, {}, view("\"0100000000000000000000000000zz00\""));
  gearbox::tick(base);
  assert(gearbox::now().to == NoGear);
  // Another build: not read at all.
  static uint8_t other[64] = {0x90};
  const game::Check first[] = {{0, "5648"}}, same[] = {{0, "9000"}};
  assert(!game::matches(uint64_t(other), first, 1) && game::matches(uint64_t(other), same, 1));
  assert(!game::matches(16, first, 1)); // nothing there
  gearbox::ready = -1, gearbox::find = real;

  Shifter s;
  s.update(1, 6, .02, false, true);
  assert(s.to == 1 && s.way() == 1 && !s.flash()); // the first one is just there
  s.update(2, 6, .02, false, true);
  assert(s.from == 1 && s.to == 2 && s.way() == 0 && s.flash() == 1);
  for (int i = 0; i < 20; i++)
    s.update(2, 6, .02, false, true);
  assert(s.way() == 1 && !s.flash());
  for (int i = 0; i < 40; i++)
    s.update(1, 6, .02, true, true);
  assert(s.to == 0); // standing
  s.update(1, 6, .02, false, true);
  assert(s.to == 1);
  for (int i = 0; i < 40; i++)
    s.update(1, 6, .02, true, false);
  assert(s.to == 1); // turned off
  s.update(NoGear, 0, .02, false, true);
  assert(s.to == NoGear);
  // One gear: only reverse shows, and nothing while it stands.
  auto one = [&](int gear, bool standing, bool single) {
    s = {};
    for (int i = 0; i < 40; i++)
      s.update(gear, 1, .02, standing, true, single);
    return s.to;
  };
  assert(one(1, false, false) == NoGear && one(1, true, false) == NoGear && one(-1, false, false) == -1 && one(-1, true, false) == NoGear);
  assert(one(1, false, true) == 1 && one(1, true, true) == 0 && one(-1, false, true) == -1);
  assert(string(Shifter::name(-1, 6)) == "R" && string(Shifter::name(0, 6)) == "N" && string(Shifter::name(6, 6)) == "6" && string(Shifter::name(1, 1)) == "D" && !*Shifter::name(NoGear, 0));

  for (int most = 1; most <= 16; most++)
    for (bool left : {false, true}) {
      Gate g{most, left, 60};
      for (int a = -1; a <= most; a++) {
        const auto p = g.at(a);
        assert(g.off(p.x, p.y) < 1e-6 && abs(p.x) <= g.wide() / 2 + 1e-6 && abs(p.y) <= 30 + 1e-6);
        for (int b = -1; b <= most; b++) {
          const auto q = g.at(b);
          assert(a == b || hypot(p.x - q.x, p.y - q.y) > 5); // each has a place of its own
          for (int i = 0; i <= 20; i++) {
            const auto m = g.between(a, b, i / 20.);
            assert(g.off(m.x, m.y) < 1e-6); // never out of the grooves
          }
          const auto e = g.between(a, b, 1), o = g.between(a, b, 0);
          assert(hypot(e.x - q.x, e.y - q.y) < 1e-6 && hypot(o.x - p.x, o.y - p.y) < 1e-6);
        }
      }
    }
  // Why it is not on the screen comes before "Saved", not before trouble.
  const char *const was = status, *const hid = hiddenBy;
  status = "Saved", hiddenBy = "Was hidden by a pop-up";
  assert(string(noteFor("Not driving", true)) == hiddenBy && string(noteFor("Not driving", false)) == "Not driving");
  status = "Could not access INI";
  assert(string(noteFor("Not driving", true)) == status);
  status = "Saved", hiddenBy = "";
  assert(string(noteFor("Not driving", true)) == status);
  status = was, hiddenBy = hid;
  puts("Gears: read, changed and laid out");
}
