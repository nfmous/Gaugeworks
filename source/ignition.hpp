// What the speedometer does when the engine starts: two dashes, 0, a sweep up and back
// down, while the RPM line fills at once and drains slowly. Included once by hud.cpp.
#pragma once
constexpr int Dashes = -1; // in place of a speed
struct Ignition {
  int ride = 0, was = -1; // which time in a car; the engine a moment ago: 1 on, 0 off, -1 not known
  double since = 0, off = 0, t = NAN; // seconds in the car, with the engine off, into the start
  bool started = false, dead = false; // dead: it went off on the way and the car has stopped
  // What to show instead of the real thing.
  bool dashes = false, waiting = false;
  double sweep = 0, blip = 0; // a speed and a part of the line; the real one counts when it is higher
  static double ease(double x) {
    x = clamp(x, 0., 1.);
    return x * x * (3 - 2 * x);
  }
  bool active() const { return dashes || isfinite(t); }
  void clear() { dashes = waiting = false, sweep = blip = 0; }
  void show(double p) { // p: how far into the start, 0 to 1
    dashes = p < .15;
    sweep = V(StartTop) * (p < .22 ? 0 : p < .42 ? ease((p - .22) / .2) : 1 - ease((p - .42) / .58));
    blip = V(StartFill) * (p < .15 ? 1 - pow(1 - p / .15, 2) : 1 - ease((p - .15) / .85));
  }
  void update(int ride_, int running, double mps, double dt) {
    clear();
    if (ride_ != ride)
      *this = {}, ride = ride_;
    since += dt;
    const bool slow = mps < 2.2; // 5 mph: no show while really driving
    if (running == 0) {
      off += dt, t = NAN;
      // The real speed until the car stands still, and again when it really rolls.
      dead = started && off > .3 && (dead ? slow : mps < .5);
      waiting = !started || dead;
    } else if (running == 1) {
      if (slow && (!started ? was == 0 || V(StartUp) == 2 : was == 0 && off > .3))
        t = 0;
      started = true, dead = false, off = 0;
    }
    if (running >= 0)
      was = running;
    if (!V(StartUp)) {
      t = NAN, waiting = false;
      return;
    }
    if (isfinite(t)) {
      if (t < V(StartTime)) {
        show(t / V(StartTime));
        t += dt;
        return;
      }
      t = NAN;
    }
    dashes = waiting || slow && since < .35; // the engine was already on: a moment of dashes only
  }
} ignition;
