// The gear, as the game itself has it (build 1.0.2.1). Every car has a gearbox record: the
// gear it is in, the one it is changing to, and a ratio for each. A ratio below 0 is
// reverse, 0 is neutral. Nothing is guessed: what cannot be read is not shown.
#pragma once
constexpr int NoGear = -99; // R is -1, N 0, then 1, 2, 3
namespace gearbox {
const game::Check CODE[] = {
    {0xD35050, "564883ec20e8762270ff4885c0741e"}, // a handle to its vehicle, or to nothing
    {0xD35065, "baa9aa20f8"},
    {0x5056860, "89c82500003e003d00000400753a81e1ffff01000faf0d6977b605488b056e77b60583c1100fb70448483dffff00007417488b0d6877b605480faf810801000048038100010000c3"}, // a vehicle's number to its record
    {0x4AAEC39, "8b889c000000e81c7c5a008b80e4000000"}, // that number, and how many gears
    {0x24E57C3, "8b8481e40000008981c4000000"},         // reverse, first, current
    {0x5199D03, "8b86c4000000"},
    {0x5199D19, "488b4e28"}, // the ratios
    {0x5199D36, "8b8ee8000000"},
    {0x519A531, "8bbec40000008b8ecc000000"}, // current and wanted
};
const uint32_t STRIDE = 0xABBDFE4, INDEX = 0xABBDFF0, RECORDS = 0xABBE000;
struct Reading {
  int now = NoGear, to = NoGear, most = 0; // the gear, the next one, how many forward
};
using Find = uint64_t (*)(const void *handle);
Find find = nullptr; // the game's own function; the tests have another
atomic<int> ready{-1}; // not checked yet
// In here a vehicle without a gearbox, such as a helicopter, is told apart from a car: the
// game's function for the number of gears is not, and crashes.
inline bool look(uint64_t base, const void *handle, Reading &out) {
  using game::get;
  const uint64_t car = find(handle);
  if (!car)
    return false;
  const uint32_t id = get<uint32_t>(car + 0x9C);
  if ((id & 0x3E0000) != 0x40000)
    return false;
  const uint32_t slot = (id & 0x1FFFF) * get<uint32_t>(base + STRIDE) + 0x10;
  const uint64_t n = get<uint16_t>(get<uint64_t>(base + INDEX) + uint64_t(slot) * 2), all = get<uint64_t>(base + RECORDS);
  if (n == 0xFFFF || !all)
    return false;
  const uint64_t box = n * get<uint64_t>(all + 0x108) + get<uint64_t>(all + 0x100) + 0x10;
  const uint32_t count = get<uint32_t>(box + 0xD4), now = get<uint32_t>(box + 0xC4), to = get<uint32_t>(box + 0xCC), first = get<uint32_t>(box + 0xE8);
  const uint64_t ratios = get<uint64_t>(box + 0x28);
  if (!count || count > 16 || now >= count || to >= count || first >= count || !ratios)
    return false;
  float r[16];
  for (uint32_t i = 0; i < count; i++)
    if (r[i] = get<float>(ratios + i * 4); !isfinite(r[i]) || abs(r[i]) > 1000)
      return false;
  auto name = [&](uint32_t i) { return r[i] < 0 ? -1 : r[i] == 0 ? 0 : i < first ? NoGear : int(i - first) + 1; };
  if (r[first] <= 0 || name(now) == NoGear || name(to) == NoGear)
    return false;
  out = {name(now), name(to), int(count - first)};
  return true;
}
inline bool read(uint64_t base, const void *handle, Reading &out) {
  __try {
    return look(base, handle, out);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    ready = 0; // never again
    return false;
  }
}
mutex lock;
alignas(16) uint8_t handle[16];
chrono::steady_clock::time_point told, seen; // when the script named the car; when the gear was read
Reading last;
// The car the player drives, from the script: its handle as 32 hex digits, or "" for none.
inline void receive(void *, vise_str_view_t, vise_str_view_t payload) {
  if (!payload.data || payload.len != 34 || payload.data[0] != '"') {
    lock_guard<mutex> hold(lock);
    told = seen = {};
    return;
  }
  uint8_t next[16];
  for (int i = 0; i < 16; i++)
    if (from_chars(payload.data + 1 + i * 2, payload.data + 3 + i * 2, next[i], 16).ptr != payload.data + 3 + i * 2)
      return;
  lock_guard<mutex> hold(lock);
  memcpy(handle, next, 16);
  told = chrono::steady_clock::now();
}
// On the game's script thread, where the game's functions may be called.
inline void tick(uint64_t base) {
  if (!base || !ready)
    return;
  const auto now = chrono::steady_clock::now();
  alignas(16) uint8_t car[16];
  {
    lock_guard<mutex> hold(lock);
    if (now - told > chrono::milliseconds(600))
      return;
    memcpy(car, handle, 16);
  }
  if (ready < 0) {
    ready = game::matches(base, CODE, size(CODE));
    if (ready && !find)
      find = Find(base + CODE[0].at);
    if (!ready)
      return;
  }
  Reading r;
  if (!read(base, car, r))
    return;
  lock_guard<mutex> hold(lock);
  last = r, seen = now;
}
inline Reading now() {
  lock_guard<mutex> hold(lock);
  return chrono::steady_clock::now() - seen < chrono::milliseconds(500) ? last : Reading{};
}
} // namespace gearbox
// The gear shown: the one the game changes to, with the time since, for the knob's way there.
struct Shifter {
  static constexpr double Travel = .24; // seconds from one gear to another
  int from = NoGear, to = NoGear, most = 0;
  double t = 9, still = 0;
  // idle: N while the car stands, whatever the game has in. single: also show the only
  // forward gear of a car, which tells nothing; else such a car shows reverse and no more.
  void update(int gear, int count, double dt, bool standing, bool idle, bool single = true) {
    still = standing ? still + dt : 0;
    t = min(9., t + dt);
    if (idle && gear != NoGear && still > .5)
      gear = 0;
    if (count == 1 && gear >= 0 && !single)
      gear = NoGear;
    if (gear == NoGear || count != most)
      from = gear, t = 9;
    else if (gear != to)
      from = to == NoGear ? gear : to, t = to == NoGear ? 9 : 0;
    to = gear, most = gear == NoGear ? 0 : count;
  }
  double way() const { const double f = clamp(t / Travel, 0., 1.); return f * f * (3 - 2 * f); }
  double flash() const { return t < .3 ? 1 - t / .3 : 0; }
  // A single forward gear, as in most electric cars, is D.
  static const char *name(int gear, int most) {
    static const char *const names[] = {"R", "N", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
    return gear < -1 || gear > 16 ? "" : gear == 1 && most == 1 ? "D" : names[gear + 1];
  }
};
// Where the gears sit in an H-pattern, from its middle, y down.
struct Gate {
  int most;
  bool left; // R up at the left, else down at the right
  double tall;
  struct At {
    double x, y;
  };
  bool single() const { return most <= 1; }
  bool aside() const { return !single() && (left || most % 2 == 0); } // R has a column of its own
  int columns() const { return single() ? 1 : (most + 1) / 2 + aside(); }
  double pitch() const { return tall * .4; }
  double wide() const { return (columns() - 1) * pitch(); }
  int column(int gear) const {
    if (single())
      return 0;
    if (gear < 0)
      return left ? 0 : columns() - 1;
    return (gear ? gear - 1 : most > 2 ? 2 : 0) / 2 + left; // N: between 3 and 4
  }
  At at(int gear) const {
    const double up = gear == 0 ? 0 : single() ? (gear < 0 ? -1 : 1) : gear < 0 ? (left ? -1 : 1) : gear % 2 ? -1 : 1;
    return {column(gear) * pitch() - wide() / 2, up * tall / 2};
  }
  // From one gear to another, along the grooves.
  At between(int a, int b, double f) const {
    const At p[4] = {at(a), {at(a).x, 0}, {at(b).x, 0}, at(b)};
    if (at(a).x == at(b).x)
      return {p[0].x, p[0].y + (p[3].y - p[0].y) * f};
    double all = 0, step[3];
    for (int i = 0; i < 3; i++)
      all += step[i] = hypot(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y);
    double left_ = f * all;
    for (int i = 0; i < 3; i++) {
      if (left_ <= step[i] && step[i] > 0)
        return {p[i].x + (p[i + 1].x - p[i].x) * left_ / step[i], p[i].y + (p[i + 1].y - p[i].y) * left_ / step[i]};
      left_ -= step[i];
    }
    return p[3];
  }
  // How far a point is from the nearest groove.
  double off(double x, double y) const {
    auto to = [&](At a, At b) {
      const double dx = b.x - a.x, dy = b.y - a.y, n = dx * dx + dy * dy, f = n > 0 ? clamp(((x - a.x) * dx + (y - a.y) * dy) / n, 0., 1.) : 0;
      return hypot(x - a.x - f * dx, y - a.y - f * dy);
    };
    double least = to({-wide() / 2, 0}, {wide() / 2, 0});
    for (int g = -1; g <= max(most, 1); g++)
      if (g)
        least = min(least, to({at(g).x, 0}, at(g)));
    return least;
  }
};
