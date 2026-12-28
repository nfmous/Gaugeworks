// The "Engine rumble" line: bumps like those of an engine's turns, worked out from the revs
// and how hard the engine works (Motion::work). It listens to nothing. Included once by hud.cpp.
#pragma once
struct Rumble {
  static constexpr int Points = 512;
  float up[Points + 1], swell[Points + 1]; // one cycle, 0 to 1, and a slow swell on top
  double level = 0, beat = 0, depth = 0;   // how high, and the swell: some bumps rise while others fall
  Rumble() {
    const double tau = 6.283185307179586;
    // How often a tone repeats in a cycle, how strong it is, where it starts.
    constexpr double tones[][3] = {{2, .25, .4}, {3, .45, 1}, {5, 1, 0}, {8, .35, 2}, {12, .1, .7}};
    double v[Points + 1], top = 0;
    for (int i = 0; i <= Points; i++) {
      v[i] = 0;
      for (auto &t : tones)
        v[i] += t[1] * cos(t[0] * tau * i / Points + t[2]);
      top = max(top, abs(v[i]));
      swell[i] = float(.5 + .5 * cos(tau * i / Points));
    }
    for (int i = 0; i <= Points; i++)
      up[i] = float(.5 + .5 * v[i] / top);
  }
  static double look(const float *table, double turns) {
    const double p = (turns - floor(turns)) * Points;
    const int i = min(int(p), Points - 1);
    return table[i] + (table[i + 1] - table[i]) * (p - i);
  }
  // Height from 0 to 1 at a place on the line, 0 to 1, with the cycle moved on by travel.
  double height(double part, double travel) const {
    return level * (1 - depth * look(swell, part * 1.7 + beat)) * look(up, part - travel);
  }
  // The line for this frame. bar: revs, 0 to 1; beat: from Motion, in turns.
  static const Rumble &now(double bar, double work, double beat) {
    static Rumble r;
    r.level = min(1., work), r.depth = .2 + .5 * clamp(bar, 0., 1.), r.beat = beat;
    return r;
  }
};
