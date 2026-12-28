// The RPM line: one height for every point along it, from a formula, so it cannot
// break. Included once by hud.cpp. It is painted one pixel column at a time on whole
// pixels, each pixel exactly once, so no pieces meet and nothing overlaps.
#pragma once
#include "pattern.hpp"
enum Shape { SoftBend, Swoosh, Wave, Hills, EngineWave, EngineRumble, FirstPattern };
struct Curve {
  int shape;
  double w, rise, soft, bump, revs, travel; // HUD units; travel in radians, for EngineRumble in cycles
  const Rumble *rumble = nullptr;    // for EngineRumble
  const Pattern *pattern = nullptr;    // from FirstPattern on; revs is then its height, travel in HUD units
  double total() const { return w + rise; }
  // Engine rumble uses more of the line: full height sooner from both ends.
  static double wide(double fade) { return 1 - pow(1 - fade * fade, 3); }
  // Height above the base at u. Every term is smooth and none goes below the base.
  double up(double u) const {
    const double tau = 6.283185307;
    if (shape == Swoosh)
      return rise * pow(clamp(u / total(), 0., 1.), 1 + 24 / (soft + 2));
    double h = soft * log1p(exp((u - w) / soft)); // flat, then a 45 degree climb
    if (u <= 0 || u >= w)
      return h;
    if (shape == Wave)
      h += bump * .5 * (1 - cos(tau * u / w * max(1., round(w / 54))));
    else if (shape == Hills)
      for (int i = 0; i < 3; i++) {
        double k = (u / w - (.2 + .27 * i)) / .075;
        h += bump * (.45 + .275 * i) * exp(-k * k) * sat(u / 8);
      }
    else if (shape == EngineWave) {
      double fade = sin(tau / 2 * u / w);
      h += bump * (.12 + .88 * revs) * fade * fade * (.5 + .5 * sin(tau * u / 46 - travel));
    } else if (shape == EngineRumble && rumble) {
      double fade = sin(tau / 2 * u / w);
      h += bump * wide(fade) * rumble->height(u / w, travel);
    } else if (pattern)
      h += revs * pattern->height * pattern->fade(u, w) * pattern->at(u - travel);
    return h;
  }
  double slope(double u) const { return (up(u + .05) - up(u - .05)) / .1; }
};
// The curve at the four sample points of every pixel column, for all lines of a frame. Only
// revs and travel change while driving, so everything else is worked out once.
struct Samples {
  struct At {
    double still, wave, s, c; // the line at rest, how much of the movement it gets, and for that: where it is
  };
  vector<At> at;
  struct Now { double up, wide; }; // wide: how much a slope thickens the line, seen upright
  vector<Now> now;
  Curve c{};
  double x = 0, z = 0, ends = 0;
  int first = 0;
  static bool moves(const Curve &c) { return c.shape >= EngineWave; }
  void update(const Curve &n, double x_, double z_) {
    const bool same = !at.empty() && x_ == x && z_ == z && n.shape == c.shape && n.w == c.w && n.rise == c.rise &&
                      n.soft == c.soft && n.bump == c.bump && (!n.pattern || n.pattern->ends == ends);
    if (same && (!moves(n) || n.revs == c.revs && n.travel == c.travel && n.shape < EngineRumble))
      return;
    c = n;
    if (!same) {
      x = x_, z = z_, ends = c.pattern ? c.pattern->ends : 0, first = int(floor(x)) - 1;
      at.resize(4 * max(1, int(ceil(x + (c.total() + 4) * z)) - first + 1));
      now.resize(at.size());
      Curve flat = c;
      if (moves(c))
        flat.shape = SoftBend, flat.pattern = nullptr;
      const double tau = 6.283185307;
      for (size_t i = 0; i < at.size(); i++) {
        const double u = (first + (i + .5) / 4 - x) / z;
        const bool in = moves(c) && u > 0 && u < c.w;
        const double fade = in ? sin(tau / 2 * u / c.w) : 0;
        auto &a = at[i];
        a.still = flat.up(u);
        if (c.pattern)
          a.wave = in ? c.pattern->fade(u, c.w) : 0, a.s = u;
        else if (c.rumble)
          a.wave = c.bump * Curve::wide(fade), a.s = u / c.w;
        else
          a.wave = c.bump * fade * fade, a.s = sin(tau * u / 46), a.c = cos(tau * u / 46);
      }
    }
    const double high = .12 + .88 * c.revs, st = sin(c.travel), ct = cos(c.travel), tall = c.pattern ? c.revs * c.pattern->height : 0;
    const size_t count = at.size();
    for (size_t i = 0; i < count; i++) {
      const auto &a = at[i];
      double up = a.still;
      if (a.wave)
        up += a.wave * (c.pattern ? tall * c.pattern->at(a.s - c.travel) : c.rumble ? c.rumble->height(a.s, c.travel) : high * (.5 + .5 * (a.s * ct - a.c * st)));
      now[i].up = up;
    }
    // The slope at a point, from the points on both sides of it.
    const double per = 2 * z;
    for (size_t i = 0; i < count; i++) {
      const double slope = i && i + 1 < count ? (now[i + 1].up - now[i - 1].up) * per : 0;
      now[i].wide = sqrt(1 + slope * slope);
    }
  }
  const Now *column(int n) const {
    const int i = n - first;
    return i >= 0 && size_t(i) * 4 + 3 < now.size() ? &now[size_t(i) * 4] : nullptr;
  }
} samples;
struct Ribbon {
  const vise_draw_api_v1 *d;
  double x, y, z, alpha; // pixels of the line's start on its base, scale
  Sheet *under = nullptr; // set: drawn by the game, in slices
  struct Layer { // from its start to its end, both round
    double from, end, thick;
  };
  struct Run {
    int y, h, from; // from: the column it started at
    int r, g, b, a; // 0 to 255
    // Differences this small cannot be seen, and one piece can stand for many pixels.
    static constexpr int Same = 3;
    bool like(const Run &o) const { return abs(a - o.a) <= Same && abs(r - o.r) <= Same && abs(g - o.g) <= Same && abs(b - o.b) <= Same; }
  };
  // The same line from ready-made pieces: 8 pixels wide where it is nearly straight,
  // down to 1 where it bends or ends.
  template <class F> void slices(const Curve &c, double from, double end, double thick, F shade) {
    const double r = thick / 2, slopes = Sheet::Slopes / 2, off = c.pattern ? .4 : .15; // px
    const uint32_t rod = under->rod(thick * z);
    if (!rod) {
      under->full = true;
      return;
    }
    const int tall = Sheet::rodHeight(thick * z), last = int(ceil(x + end * z));
    for (int column = int(floor(x + from * z)); column < last;) {
      for (int n = 8;; n /= 2) {
        const double u = (column + n / 2. - x) / z, side = n / 2. / z, up = c.up(u);
        const double cell = round(clamp(c.slope(u) * Sheet::PerSlope, -slopes, slopes)), s = cell / Sheet::PerSlope;
        if (n > 1 && (column + n > last || u - side < from + r || u + side > end - r ||
                      abs((c.up(u + side) - up) * z - s * n / 2) > off || abs((c.up(u - side) - up) * z + s * n / 2) > off))
          continue;
        double k = 1;
        if (n == 1) { // round ends, and slopes steeper than the pieces
          double sum = 0;
          for (int i = 0; i < 4; i++) {
            double e = min((column + (i + .5) / 4 - x) / z - from, end - (column + (i + .5) / 4 - x) / z);
            sum += e <= 0 ? 0 : e < r ? sqrt(1 - (1 - e / r) * (1 - e / r)) : 1;
          }
          double steep = c.slope(u);
          k = sum / 4 * sqrt((1 + steep * steep) / (1 + s * s));
        }
        if (k > 0) {
          pair<Tint, double> ink = shade(u);
          const int cut = 4 - n / 2;
          const double aside = cut + n / 2. - 4;
          under->put(rod, column, y - up * z - (tall / 2. - s * aside) * k, n, tall * k, ink.first, alpha * ink.second,
                     (cell + slopes) * Sheet::Step + 1 + cut, 0, n, tall);
        }
        column += n;
        break;
      }
    }
  }
  // One line: shade(u) gives color and opacity.
  template <class F> void paint(const Curve &c, double from, double end, double thick, F shade) {
    const Layer one{from, end, thick};
    paint(c, &one, 1, [&](int, double u) { return shade(u); });
  }
  // Lines on top of each other, the lowest first; shade(layer, u). They are mixed here, so
  // the overlay gets each pixel once, whatever the number of layers.
  template <class F> void paint(const Curve &c, const Layer *layers, int count, F shade) {
    if (under) {
      for (int n = 0; n < count; n++)
        if (layers[n].end > layers[n].from)
          slices(c, layers[n].from, layers[n].end, layers[n].thick, [&](double u) { return shade(n, u); });
      return;
    }
    double from = 1e9, end = -1e9;
    for (int n = 0; n < count; n++)
      if (layers[n].end > layers[n].from)
        from = min(from, layers[n].from), end = max(end, layers[n].end);
    if (end <= from)
      return;
    struct Cell { float r, g, b, a; }; // times a
    static vector<float> cover, kept;
    int keptBase = 0;
    static vector<Cell> cells;
    static vector<Run> runs, held;
    held.clear();
    samples.update(c, x, z);
    auto flush = [&](const Run &n, int to) {
      d->draw_rect(d->ctx, float(n.from), float(n.y), float(to - n.from), float(n.h), n.r / 255.f, n.g / 255.f, n.b / 255.f, n.a / 255.f, 0);
    };
    const int last = int(ceil(x + end * z));
    auto run = [&](const Cell &k, int row, int column) {
      if (k.a < .5f / 255)
        return;
      const float up = 255 / k.a;
      const Run n{row, 1, column, min(255, int(k.r * up + .5f)), min(255, int(k.g * up + .5f)), min(255, int(k.b * up + .5f)), min(255, int(k.a * 255 + .5f))};
      if (!runs.empty() && runs.back().y + runs.back().h == n.y && runs.back().like(n))
        runs.back().h++;
      else
        runs.push_back(n);
    };
    auto over = [](Cell &to, const Tint &ink, float a) {
      const float rest = 1 - a;
      to = {ink.r * a + to.r * rest, ink.g * a + to.g * rest, ink.b * a + to.b * rest, a + to.a * rest};
    };
    static vector<pair<Tint, float>> inks;
    for (int column = int(floor(x + from * z)); column < last; column++) {
      const Samples::Now *here = samples.column(column);
      cells.clear(), runs.clear();
      int base = 0;       // the row of the first cell
      double whole = 0;   // cover is of a line this thick, away from its ends
      int coverBase = 0;
      bool same = true; // all layers so far, in inks, have one thickness and are away from their ends
      double sameThick = 0;
      inks.clear();
      for (int n = 0; n < count && here; n++) {
        const Layer &l = layers[n];
        const double r = l.thick / 2, left = (column + .125 - x) / z, right = (column + .875 - x) / z;
        if (l.end <= l.from || right <= l.from || left >= l.end)
          continue;
        const bool inner = left - l.from >= r && l.end - right >= r;
        if (!inner || whole != l.thick) {
          double lo[4], hi[4], top = 1e9, foot = -1e9;
          for (int i = 0; i < 4; i++) {
            const double u = (column + (i + .5) / 4 - x) / z, edge = min(u - l.from, l.end - u);
            lo[i] = hi[i] = 0;
            if (edge <= 0)
              continue;
            double half = r * here[i].wide;
            if (edge < r)
              half *= sqrt(1 - (1 - edge / r) * (1 - edge / r));
            lo[i] = y - (here[i].up + half) * z;
            hi[i] = y - (here[i].up - half) * z;
            top = min(top, lo[i]);
            foot = max(foot, hi[i]);
          }
          whole = inner ? l.thick : 0;
          cover.clear();
          if (foot <= top)
            continue;
          coverBase = int(floor(top));
          cover.assign(int(ceil(foot)) - coverBase, 0.f);
          for (int i = 0; i < 4; i++) {
            if (hi[i] <= lo[i])
              continue;
            const double a = lo[i] - coverBase, b = hi[i] - coverBase;
            const int j0 = int(a), j1 = min(int(b), int(cover.size()) - 1);
            if (j0 == j1)
              cover[j0] += float((b - a) / 4);
            else {
              cover[j0] += float((j0 + 1 - a) / 4);
              for (int j = j0 + 1; j < j1; j++)
                cover[j] += .25f;
              cover[j1] += float((b - j1) / 4);
            }
          }
        }
        const pair<Tint, double> ink = shade(n, (column + .5 - x) / z);
        const float strong = float(alpha * sat(ink.second));
        if (strong <= 0 || cover.empty())
          continue;
        // Most columns: every layer covers the same, so they are mixed at the end, once for
        // all of the solid middle.
        if (same && inner && (inks.empty() || sameThick == l.thick)) {
          if (inks.empty())
            kept = cover, keptBase = coverBase, sameThick = l.thick;
          inks.push_back({ink.first, strong});
          continue;
        }
        if (!inks.empty()) { // not so after all
          base = keptBase, cells.assign(kept.size(), Cell{});
          for (auto &k : inks)
            for (size_t j = 0; j < kept.size(); j++)
              over(cells[j], k.first, k.second * min(1.f, kept[j]));
          inks.clear();
        }
        same = false;
        if (cells.empty())
          base = coverBase;
        if (coverBase < base)
          cells.insert(cells.begin(), base - coverBase, Cell{}), base = coverBase;
        if (coverBase + cover.size() > base + cells.size())
          cells.resize(coverBase + cover.size() - base, Cell{});
        Cell *to = cells.data() + (coverBase - base);
        for (size_t j = 0; j < cover.size(); j++)
          over(to[j], ink.first, strong * min(1.f, cover[j]));
      }
      for (size_t j = 0; !inks.empty() && j < kept.size(); j++) {
        if (j && kept[j] == kept[j - 1] && !runs.empty()) {
          runs.back().h++;
          continue;
        }
        Cell k{};
        for (auto &n : inks)
          over(k, n.first, n.second * min(1.f, kept[j]));
        run(k, keptBase + int(j), column);
      }
      for (size_t j = 0; j < cells.size(); j++)
        run(cells[j], base + int(j), column);
      // Each piece goes on for as long as the next columns have nearly the same one.
      for (auto &n : held) {
        auto on = find_if(runs.begin(), runs.end(), [&](const Run &o) { return o.y == n.y && o.h == n.h; });
        if (on != runs.end() && on->like(n))
          *on = n;
        else
          flush(n, column);
      }
      held.swap(runs);
    }
    for (auto &n : held)
      flush(n, last);
  }
};
