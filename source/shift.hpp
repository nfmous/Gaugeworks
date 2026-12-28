// Gear changes, and the sparks at the tip of the RPM line. Included once by hud.cpp, before
// Motion, which has one of each.
#pragma once
// The game does not tell the gear. In a gear the revs go with the road speed, so when they
// move apart within a fifth of a second it was changed. Lifting off or braking moves both.
struct Gears {
  static constexpr int Kept = 64;
  struct At {
    double t, revs, speed;
  } past[Kept];
  int count = 0;
  double rest = 0; // before another one counts
  bool changed(double t, double dt, double revs, double speed) {
    rest = max(0., rest - dt);
    int gone = 0;
    while (gone < count && (t - past[gone].t > .22 || count - gone >= Kept))
      gone++;
    for (int i = gone; i < count; i++)
      past[i - gone] = past[i];
    count -= gone;
    bool found = false;
    if (speed > 3 && !rest)
      for (int i = 0; i < count && !found; i++) {
        const At &a = past[i];
        if (a.speed <= 3 || a.revs <= .1)
          continue;
        const double ratio = revs / speed / (a.revs / a.speed);
        found = ratio < .87 && revs < a.revs - .07 || ratio > 1.18 && revs > a.revs + .07;
      }
    if (found)
      count = 0, rest = .4;
    past[count++] = {t, revs, speed};
    return found;
  }
};
// How far down the line is thrown after a gear change, 0 to 1: there in no time, back slowly.
struct Slam {
  static constexpr double Down = .06; // seconds
  double t = NAN, from = 0, now = 0;
  void hit() { from = now, t = 0; }
  double update(double dt, double rise) {
    if (!isfinite(t))
      return now = 0;
    t += dt;
    const double back = clamp((t - Down) / rise, 0., 1.);
    now = t < Down ? from + (1 - from) * t / Down : 1 - back * back * (3 - 2 * back);
    if (back >= 1)
      t = NAN;
    return now;
  }
};
struct Sparks {
  struct Spark {
    double at, x, y, vx, vy, age, life; // at: where on the line it began; x, y from there, px, y down
  };
  vector<Spark> list;
  double owed = 0;
  uint32_t seed = 7;
  double any() { return (seed = seed * 1664525u + 1013904223u) / 4294967296.; }
  // much: 0 none to 1 the most.
  void update(double dt, double much, double tip) {
    for (auto &s : list)
      s.age += dt, s.vy += 150 * dt, s.x += s.vx * dt, s.y += s.vy * dt;
    list.erase(remove_if(list.begin(), list.end(), [](const Spark &s) { return s.age >= s.life; }), list.end());
    owed = much > 0 ? min(3., owed + 40 * much * dt) : 0;
    for (; owed >= 1; owed--)
      if (list.size() < 16)
        list.push_back({tip, 0, 0, -28 + 62 * any(), -18 - 40 * any(), 0, .18 + .24 * any()});
  }
};
