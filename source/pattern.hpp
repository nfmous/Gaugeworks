// Patterns for the RPM line, each a formula from 0 to 1 that is repeated along it. Included
// once by curve.hpp. A formula is worked out into a table when a setting changes, so a frame
// only looks heights up.
#pragma once
enum Patterns { Ripple, Zigzag, Pulses, Heartbeat, Bursts, RoughRoad, PatternCount };
struct Pattern {
  static constexpr int Cycles = 8, Per = 512, Size = Cycles * Per; // every formula repeats after 8
  // Steeper than this the line would get thick and thin. Beneath the interface it is made of
  // ready pieces, which are not as steep, and too few for sharp turns.
  static constexpr double Steepest = 2.2, Gentle = 1.1;
  int kind = -1;
  double length = 0, sharp = 0, lean = 0, second = 0, ratio = 1, ends = 0, bump = 0; // the settings
  double limit = Steepest;
  double height = 0; // the bump, lower when it would be too steep
  vector<float> table;
  // p: how many repeats along. sharp: 0 round to 1 pointed.
  static double formula(int kind, double p, double sharp, double lean) {
    const double tau = 6.283185307;
    p += .14 * lean * sin(tau * p); // steep on one side, long on the other
    const double wave = sin(tau * p), part = p - floor(p);
    auto hump = [&](double at, double wide) { return exp(-pow((part - at) / wide, 2)); };
    switch (kind) {
    case Ripple: return pow(.5 + .5 * wave, 1 + 4 * sharp);
    case Zigzag: {
      const double k = .93 + .069 * sqrt(sharp);
      return .5 + .5 * asin(k * wave) / asin(k);
    }
    case Pulses: {
      const double k = .5 + 6 * sharp;
      return .5 + .5 * tanh(k * wave) / tanh(k);
    }
    case Heartbeat: { // a small wave, the beat with a dip on each side, a wave
      const double wide = .075 - .04 * sharp;
      return clamp(.18 + .14 * hump(.12, .05) - .16 * hump(.4 - 2 * wide, wide) + .82 * hump(.4, wide) - .18 * hump(.4 + 2 * wide, wide) + .24 * hump(.74, .07), 0., 1.);
    }
    case Bursts: // waves that swell and die down, four at a time
      return pow(.5 - .5 * cos(tau * p / 4), 1 + 2 * sharp) * (.5 + .5 * wave);
    default: { // waves whose lengths do not fit together
      const double fine = .25 + .75 * sharp, all = 1 + .8 * fine;
      return .5 + .5 * (.6 * wave + .4 * sin(tau * p * .625 + 1) + fine * (.5 * sin(tau * p * 1.75 + 2) + .3 * sin(tau * p * 2.875 + 4))) / all;
    }
    }
  }
  // A heartbeat needs room for its steep beat, a burst is several waves.
  double span() const { return length * (kind == Heartbeat ? 2 : kind == Bursts ? .6 : 1); }
  double at(double u) const { // u in HUD units
    const double one = span();
    double value = look(u / one);
    return second > 0 ? value + (look(u / (one * ratio) + .37) - value) * second : value;
  }
  double look(double p) const {
    p = (p * (1. / Cycles)), p = (p - floor(p)) * Size;
    const int i = min(int(p), Size - 1);
    return table[i] + (table[i + 1] - table[i]) * (p - i);
  }
  // 1 along the line, down to 0 at both of its ends.
  double fade(double u, double w) const {
    const double t = clamp(min(u, w - u) / (w * .5 * max(.15, ends)), 0., 1.);
    return t * t * (3 - 2 * t);
  }
  double steep() const { // the most it climbs, per HUD unit of a bump of 1
    double most = 0;
    for (int i = 0; i < Size; i++)
      most = max(most, abs(double(table[i + 1]) - table[i]) * Per);
    return most / span() * (1 - second + second / ratio);
  }
  void bake(double hard) {
    table.resize(Size + 1);
    for (int i = 0; i <= Size; i++)
      table[i] = float(formula(kind, double(i) / Per, hard, lean));
  }
  bool operator==(const Pattern &o) const {
    return kind == o.kind && length == o.length && sharp == o.sharp && lean == o.lean && second == o.second && ratio == o.ratio && ends == o.ends && bump == o.bump && limit == o.limit;
  }
  // Too steep for its height: rounder first, and only then lower.
  void make() {
    bake(sharp);
    if (bump * steep() > limit) {
      double lo = 0, hi = sharp;
      for (int i = 0; i < 6; i++) {
        const double half = (lo + hi) / 2;
        bake(half);
        (bump * steep() > limit ? hi : lo) = half;
      }
      bake(lo);
    }
    height = min(bump, limit / max(1e-6, steep()));
  }
  // The one made from these settings, made again only when one of them changed.
  static const Pattern &of(Pattern want) {
    static Pattern both[2];
    Pattern &now = both[want.limit == Gentle];
    if (!(want == now))
      want.make(), now = move(want);
    return now;
  }
};
