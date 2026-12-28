// Tests for radio.hpp. Included once by test.cpp.
#pragma once
double song(double t) { // four chords, a bass drum and a hi-hat
  const double notes[] = {110, 130.8, 98, 146.8}, hz = notes[int(t) % 4], beat = fmod(t, .5), hat = fmod(t, .25);
  double v = 0;
  for (int k = 1; k < 9; k++)
    v += .12 / k * sin(6.283185 * hz * 2 * k * t);
  static uint32_t seed = 5;
  seed = seed * 1664525u + 1013904223u;
  return v + .6 * sin(6.283185 * 55 * beat) * exp(-beat * 16) + .1 * (seed / 2147483648. - 1) * exp(-hat * 60);
}
void testRadio(const vise_draw_api_v1 &e) {
  using namespace radio;
  // Each tone lights its own bar, whatever the volume.
  double cost = 0;
  int updates = 0, last = -1;
  for (double hz : {60., 120., 250., 500., 1000., 2000., 4000., 8000.}) {
    int own = -1;
    for (double loud : {.002, .5}) {
      auto ear = make_unique<Ear>();
      double t = 0;
      for (int i = 0; i < 60; i++) {
        for (int j = 0; j < 800; j++, t += 1 / 48000.)
          ear->push(float(loud * sin(6.283185 * hz * t)));
        const auto start = chrono::steady_clock::now();
        ear->update(1 / 60.);
        cost += chrono::duration<double, micro>(chrono::steady_clock::now() - start).count(), updates++;
      }
      const int top = int(max_element(ear->level.begin(), ear->level.end()) - ear->level.begin());
      assert(ear->level[top] > .95 && (own < 0 || own == top) && !ear->silent);
      assert(ear->edge[top] <= hz * Size / 48000 + 1.5 && ear->edge[top + 1] >= hz * Size / 48000 - 1.5);
      for (int n = 0; n < Bands; n++)
        assert(abs(n - top) < 5 || ear->level[n] < .15);
      own = top;
    }
    assert(own > last), last = own;
  }
  // A song moves many bars, on the beat, and silence empties them.
  auto ear = make_unique<Ear>();
  double t = 0, deepHigh = 0, deepLow = 1, moved = 0;
  int lit = 0;
  Levels before{};
  for (int i = 0; i < 360; i++) {
    for (int j = 0; j < 800; j++, t += 1 / 48000.)
      ear->push(float(song(t)));
    ear->update(1 / 60.);
    for (int n = 0; n < Bands; n++)
      assert(ear->level[n] >= 0 && ear->level[n] <= 1), moved += i > 60 ? abs(ear->level[n] - before[n]) : 0;
    before = ear->level;
    if (i > 60)
      deepHigh = max(deepHigh, double(ear->level[2])), deepLow = min(deepLow, double(ear->level[2]));
  }
  for (float v : ear->level)
    lit += v > .2;
  printf("Radio: %d of 32 tones lit by a song, bass from %.2f to %.2f, moving %.3f a frame, %.0f us each\n", lit, deepLow, deepHigh, moved / 300 / 32, cost / updates);
  assert(lit > 8 && deepHigh - deepLow > .3 && moved / 300 / 32 > .005);
  for (int i = 0; i < 90; i++) {
    for (int j = 0; j < 800; j++)
      ear->push(i % 9 ? 0 : NAN); // nothing odd gets in either
    ear->update(1 / 60.);
  }
  for (float v : ear->level)
    assert(v < .01);
  assert(ear->silent > 1);
  // A made-up game: another version is left alone, and only the group "Radio" is heard.
  {
    vector<uint8_t> image(tap::RADIO + 64);
    vise_host_api_v1 host{sizeof host};
    static int hooks;
    hooks = 0;
    host.register_hook = [](void *, const vise_hook_desc_v1 *d, vise_handle_t *) -> vise_status_t {
      hooks++, assert(d->target_rva == tap::STEP && d->expected_len == sizeof tap::HEAD);
      *d->original = (void *)+[](uintptr_t) -> uintptr_t { return 7; };
      return VISE_OK;
    };
    host.unregister_hook = [](void *, vise_handle_t) -> vise_status_t { return hooks--, VISE_OK; };
    const uint64_t base = uint64_t(image.data());
    assert(!tap::hook(host, 0, 0) && tap::tried && !hooks);
    tap::tried = false;
    assert(!tap::hook(host, base, image.size()) && !hooks);
    want();
    assert(!running); // nothing to listen to: no thread
    Levels l;
    assert(!hear(l) && note().find("another game version") != string::npos && note().empty());
    tap::tried = false;
    memcpy(&image[tap::STEP], tap::HEAD, sizeof tap::HEAD), memcpy(&image[tap::STEP + sizeof tap::HEAD], tap::NEXT, sizeof tap::NEXT);
    memcpy(&image[tap::READS_MANAGER], tap::MANAGER_CODE, sizeof tap::MANAGER_CODE), memcpy(&image[tap::SETS_RADIO], tap::RADIO_CODE, sizeof tap::RADIO_CODE);
    assert(tap::hook(host, base, image.size()) && hooks == 1);
    vector<uint8_t> groups(3 * tap::GROUP), manager(64);
    float left[tap::FRAME], right[tap::FRAME];
    const uint16_t mine = 1;
    auto put = [](vector<uint8_t> &to, size_t at, auto v) { memcpy(&to[at], &v, sizeof v); };
    put(image, tap::RADIO, mine), put(image, tap::MANAGER, uint64_t(manager.data()));
    put(manager, 0x14, uint32_t(3)), put(manager, 0x18, uint64_t(groups.data()));
    for (int g = 0; g < 3; g++)
      put(groups, g * tap::GROUP + tap::BUFFERS, uint64_t(left)), put(groups, g * tap::GROUP + tap::BUFFERS + 8, uint64_t(right)), put(groups, g * tap::GROUP + tap::CHANNELS, uint32_t(2));
    double at = 0;
    auto play = [&](int group, double seconds, bool sound) { // as the mixer would, in real time
      const double start = clockTime();
      for (double done = 0; done < seconds; done += tap::FRAME / 48000.) {
        for (uint32_t i = 0; i < tap::FRAME; i++, at += 1 / 48000.)
          left[i] = right[i] = sound ? float(song(at)) : 0;
        want();
        assert(tap::step(uintptr_t(groups.data()) + group * tap::GROUP) == 7);
        while (clockTime() - start < done)
          Sleep(1);
      }
    };
    assert(note().find("hooked") != string::npos);
    want(), Sleep(30);
    play(0, .3, true), play(2, .3, true);
    assert(running && !hear(l)); // engines and guns
    play(1, .5, true);
    assert(hear(l) && *max_element(l.begin(), l.end()) > .3f && note().find("radio heard") != string::npos);
    play(1, .4, false);
    assert(hear(l) && *max_element(l.begin(), l.end()) < .1f); // a pause in the song
    play(1, 1.4, false);
    assert(!hear(l) && note().find("off or silent") != string::npos);
    stop(host);
    assert(!running && !worker && !tap::hooked && !hooks && !tap::open);
    // Another mod was there first: ours goes in front of it, and out again.
    static int theirs;
    theirs = 0;
    auto other = +[](uintptr_t) -> uintptr_t { return theirs++, 9; };
    memcpy(&image[tap::STEP], tap::JUMP, sizeof tap::JUMP), put(image, tap::STEP + sizeof tap::JUMP, uint64_t(other));
    memcpy(&image[tap::STEP + sizeof tap::HEAD], tap::NEXT, sizeof tap::NEXT);
    assert(tap::hook(host, base, image.size()) && !hooks);
    auto entry = [&] { return *(tap::Step *)&image[tap::STEP + sizeof tap::JUMP]; };
    assert(entry() == &tap::step && entry()(0) == 9 && theirs == 1);
    stop(host);
    assert(entry() == other);
    tap::tried = false;
  }
  // The bars: over the whole line with the radio, each as tall as its tone, and empty when silent.
  show.alone = true, show.close(&e), show.again = {}, show.wait = 0;
  auto set = [](const char *k, double v) { cfg.v[Config::index(k)] = v; };
  set("ColorMove", ColorCycle), set("Width", 250), set("Incline", 0), set("ColorWild", 1);
  const Curve c{SoftBend, 250, 0, 6, 0, 0, 0};
  double tallest = 0; // of what is lit, over the line
  auto light = [&](auto level, float on, double force = 50) {
    Show::Frame f{ColorCycle, 0, 250, 250, .1, 0, 0, 0, 1, 1 / 60., false};
    f.radio = on, f.force = float(force / 50);
    for (int n = 0; n < Bands; n++)
      f.band[n] = float(level(n));
    living.make(colors(), c.total(), 0, 0);
    for (int i = 0; i < 90; i++)
      show.draw(&e, c, f, 400, 300, 1, 1);
    array<double, 2> half{};
    tallest = 0;
    for (int j = 0; j < show.h; j++)
      for (int i = 0; i < show.w; i++)
        if (const double x = (i + .5) * Show::T - Show::Left; x > 40 && x < 160 && show.rgba[(size_t(j) * show.w + i) * 4 + 3] > 150)
          tallest = max(tallest, show.above - (j + .5) * Show::T);
    for (int j = 0; j < show.h; j++)
      for (int i = 0; i < show.w; i++)
        if (show.above - (j + .5) * Show::T > 16)
          half[(i + .5) * Show::T - Show::Left > 125] += show.rgba[(size_t(j) * show.w + i) * 4 + 3];
    return half;
  };
  const auto deep = light([](int n) { return n < 12; }, 1), high = light([](int n) { return n > 19; }, 1), none = light([](int) { return 0; }, 1);
  assert(deep[0] > 5 * deep[1] + 1000 && high[1] > 5 * high[0] + 1000 && none[0] + none[1] < deep[0] / 20);
  // Intensity: 50 changes nothing, more is always higher and never cut off, 0 stands still.
  for (float v : {0.f, .3f, .7f, 1.f})
    assert(Show::pushed(v) == v);
  for (double level : {.3, .6, 1.}) {
    double before = -1;
    for (double force : {0., 25., 50., 75., 100.}) {
      light([&](int) { return level; }, 1, force);
      if (force == 50)
        assert(abs(tallest - 56 * level) < 7);
      assert(force ? tallest > before + 2 : tallest < 8), before = tallest;
      for (int i = 0; i < show.w; i++)
        assert(show.rgba[size_t(i) * 4 + 3] < 8);
    }
  }
  light([](int) { return .3; }, 1, 100);
  const double quiet = tallest;
  light([](int) { return 1.; }, 1, 100);
  assert(tallest > quiet + 30); // loud and quiet stay apart
  show.alone = false, show.close(&e), show.dots.clear();
}
