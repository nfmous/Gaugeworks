// Going up or down, for aircraft: an arrow that blinks faster the faster it goes, and at the
// limits a warning in its place.
#pragma once
struct Climb {
  static constexpr double Level = 1.5;          // m/s, below that it flies level
  static constexpr double Slow = .8, Fast = 3;  // blinks a second; never faster, for safety
  int way = 0;       // -1 down, 1 up, 0 level
  bool warn = false; // PULL UP or STALL
  double phase = 0;
  // up: m/s. A helicopter does not stall, so it has no limit upwards.
  void update(double up, bool plane, double dt, double pull, double stall, bool words) {
    const double pace = abs(up);
    const int now = !isfinite(up) || pace < (way ? Level * .7 : Level) ? 0 : up < 0 ? -1 : 1;
    if (now != way)
      way = now, warn = false, phase = 0;
    if (!way)
      return;
    const double limit = way < 0 ? pull : stall, part = clamp((pace - Level) / max(1., limit - Level), 0., 1.);
    warn = words && (way < 0 || plane) && pace >= limit * (warn ? .85 : 1);
    phase = fmod(phase + dt * (warn ? Fast : Slow + (Fast - Slow) * part), 1);
  }
  bool lit() const { return way && phase < .6; }
  const char *word() const { return way < 0 ? "PULL UP" : "STALL"; }
};
