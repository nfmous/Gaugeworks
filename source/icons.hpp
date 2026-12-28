// The engine, fuel or battery, and handbrake icons. Included once by hud.cpp, after
// sheet.hpp. Each is lines and one area that fills up, on a grid 28 wide and 22 high,
// drawn for the exact size in pixels.
#pragma once
enum IconKind { EngineLight, FuelPump, Battery, Handbrake };
struct Icon {
  static constexpr double Wide = 28, Tall = 22, Pen = 1.7;
  static constexpr int Steps = 12; // of a level
  struct Dot {
    double x, y;
  };
  vector<vector<Dot>> lines;
  vector<Dot> area; // what a level fills
  bool sideways = false; // from the left instead of from below

  static vector<Dot> arc(double x, double y, double r, double from, double to) {
    vector<Dot> o;
    const int n = max(2, int(abs(to - from) / 12));
    for (int i = 0; i <= n; i++) {
      const double a = (from + (to - from) * i / n) * 3.14159265 / 180;
      o.push_back({x + r * cos(a), y + r * sin(a)});
    }
    return o;
  }
  static const Icon &of(IconKind k) {
    static const array<Icon, 4> all = [] {
      array<Icon, 4> a;
      const vector<Dot> block{{6, 7.5}, {9, 7.5}, {11, 5.2}, {18, 5.2}, {20.5, 8.2}, {23, 8.2}, {23, 6.7}, {26, 6.7},
                              {26, 16.7}, {23, 16.7}, {23, 15.2}, {21, 15.2}, {18.5, 18.5}, {10, 18.5}, {7.5, 16}, {6, 16}, {6, 7.5}};
      a[EngineLight].lines = {block, {{2.5, 8.5}, {2.5, 15}}, {{2.5, 11.75}, {6, 11.75}}, {{11, 2.2}, {18, 2.2}}, {{14.5, 2.2}, {14.5, 5.2}}};
      a[EngineLight].area = block;
      const vector<Dot> tank{{6, 20}, {6, 2.2}, {17, 2.2}, {17, 20}};
      a[FuelPump].lines = {tank, {{4, 20}, {19, 20}}, {{9, 5.4}, {14, 5.4}, {14, 9.6}, {9, 9.6}, {9, 5.4}},
                           {{17, 11}, {19, 11}, {20, 12}, {20, 16}, {21.3, 17.3}, {22.7, 17.3}, {24, 16}, {24, 7.8}, {20.6, 4.4}}};
      a[FuelPump].area = tank;
      const vector<Dot> cell{{3, 5}, {22.5, 5}, {22.5, 17.5}, {3, 17.5}, {3, 5}};
      a[Battery].lines = {cell, {{25.5, 9}, {25.5, 13.5}}, {{14, 7.6}, {10.6, 11.8}, {14.8, 10.7}, {11.4, 14.9}}};
      a[Battery].area = cell, a[Battery].sideways = true;
      vector<Dot> p{{11.8, 15.2}, {11.8, 6.8}, {14.2, 6.8}};
      for (auto &d : arc(14.2, 9.3, 2.5, -90, 90))
        p.push_back(d);
      p.push_back({11.8, 11.8});
      a[Handbrake].lines = {arc(14, 11, 7.6, 0, 360), p, arc(14, 11, 11.2, -45, 45), arc(14, 11, 11.2, 135, 225)};
      return a;
    }();
    return all[k];
  }
  bool inside(double x, double y) const {
    bool in = false;
    for (size_t i = 0, j = area.size() - 1; i < area.size(); j = i++)
      if ((area[i].y > y) != (area[j].y > y) && x < (area[j].x - area[i].x) * (y - area[i].y) / (area[j].y - area[i].y) + area[i].x)
        in = !in;
    return in;
  }
  // How solid the pixel at (i, j) is. unit: pixels per grid step; edge: empty pixels around.
  double solid(int i, int j, double unit, double edge, int level) const {
    const double x = (i + .5 - edge) / unit, y = (j + .5 - edge) / unit;
    double gap = 1e9;
    for (auto &l : lines)
      for (size_t n = 1; n < l.size(); n++) {
        const double dx = l[n].x - l[n - 1].x, dy = l[n].y - l[n - 1].y,
                     t = clamp(((x - l[n - 1].x) * dx + (y - l[n - 1].y) * dy) / max(1e-9, dx * dx + dy * dy), 0., 1.);
        gap = min(gap, hypot(x - l[n - 1].x - t * dx, y - l[n - 1].y - t * dy));
      }
    const double line = clamp((Pen / 2 - gap) * unit + .5, 0., 1.);
    if (level <= 0 || line >= 1)
      return line;
    double lo = 1e9, hi = -1e9;
    for (auto &d : area)
      lo = min(lo, sideways ? d.x : d.y), hi = max(hi, sideways ? d.x : d.y);
    const double at = double(level) / Steps * (hi - lo);
    double fill = 0;
    for (int n = 0; n < 16; n++) {
      const double u = x + (n % 4 - 1.5) / 4 / unit, v = y + (n / 4 - 1.5) / 4 / unit;
      fill += inside(u, v) && (sideways ? u < lo + at : v > hi - at) ? .6 / 16 : 0;
    }
    return max(line, fill);
  }
  static string key(IconKind k, double unit, int level) {
    char b[48];
    sprintf_s(b, "icon %d %.3f %d", k, unit, level);
    return b;
  }
};
// The fuel as a gauge: a background and what is drawn over it, each a picture of its own so
// each has its own color. Sizes in pixels, y down.
enum FuelStyles { FuelAsIcon, FuelBar, FuelTriangle, FuelDial };
struct Gauge {
  static constexpr int Steps = 60; // of a level
  int style;
  double w, h, z; // z: pixels per HUD unit
  // The height a gauge takes up, in HUD units.
  static double tall(int style, double length, double height) {
    return style == FuelBar ? height : style == FuelTriangle ? 2 * height : length * .5 + letter(length) + 3.5;
  }
  static double letter(double length) { return max(6., length * .15); }
  static double stroke(double x, double y, double x1, double y1, double x2, double y2) { // distance to it
    const double dx = x2 - x1, dy = y2 - y1, t = clamp(((x - x1) * dx + (y - y1) * dy) / max(1e-9, dx * dx + dy * dy), 0., 1.);
    return hypot(x - x1 - t * dx, y - y1 - t * dy);
  }
  bool inside(double x, double y) const { // the bar or the triangle, all of it
    if (x < 0 || x > w || y < 0 || y > h)
      return false;
    if (style == FuelTriangle) // nothing at the left, tall at the right
      return h - y <= h * x / w;
    const double r = min(h, w) / 2;
    return hypot(x - clamp(x, r, w - r), y - h / 2) <= r;
  }
  double back(double x, double y) const {
    if (style != FuelDial)
      return cover(x, y, w);
    const double r = w / 2, band = max(2.5 * z, w * .07);
    return y > r ? 0 : clamp(band / 2 - abs(hypot(x - r, y - r) - (r - band / 2)) + .5, 0., 1.) * clamp(r - y + .5, 0., 1.);
  }
  double over(double x, double y, int step) const {
    const double level = double(step) / Steps;
    if (style != FuelDial)
      return step ? cover(x, y, w * level) : 0;
    const double r = w / 2, pen = max(1.6 * z, w * .035), band = max(2.5 * z, w * .07), a = letter(w / z) * z, top = r + 3 * z, wide = a * .55;
    // The pointer stays a little above the ends, clear of the letters.
    const double turn = (172 - 164 * level) * 3.14159265 / 180;
    double near_ = stroke(x, y, r, r - pen / 2, r + cos(turn) * r * .8, r - pen / 2 - sin(turn) * r * .8) - pen / 2;
    near_ = min(near_, hypot(x - r, y - r + pen / 2) - pen * 1.3);
    near_ = min(near_, stroke(x, y, r, pen / 2, r, band + r * .13) - pen / 2); // the dash in the middle
    const double thin = max(1.1 * z, a * .17) / 2;
    auto letters = [&](double left, bool e) {
      near_ = min(near_, stroke(x, y, left, top + thin, left, top + a - thin) - thin);
      near_ = min(near_, stroke(x, y, left, top + thin, left + wide, top + thin) - thin);
      near_ = min(near_, stroke(x, y, left, top + a / 2, left + wide * .85, top + a / 2) - thin);
      if (e)
        near_ = min(near_, stroke(x, y, left, top + a - thin, left + wide, top + a - thin) - thin);
    };
    letters(thin, true), letters(w - wide - thin, false);
    return clamp(.5 - near_, 0., 1.);
  }
  double cover(double x, double y, double until) const {
    int n = 0;
    for (int i = 0; i < 16; i++) {
      const double u = x + (i % 4 - 1.5) / 4, v = y + (i / 4 - 1.5) / 4;
      n += u <= until && inside(u, v);
    }
    return n / 16.;
  }
};
// The icons and gauges as rectangles on whole pixels, worked out again when one has to look
// different. What lies on top of each other in one, like its shadow, is mixed here, so the
// overlay gets each pixel once.
struct IconPictures {
  struct Layer {
    int shape;     // which of the shapes
    int aside;     // moved right and down, pixels
    Tint ink;
    double much;   // opacity
    bool operator==(const Layer &o) const {
      return shape == o.shape && aside == o.aside && ink.r == o.ink.r && ink.g == o.ink.g && ink.b == o.ink.b && much == o.much;
    }
  };
  struct Slot {
    string key;
    vector<Layer> layers;
    vector<Piece> pieces;
    vector<uint8_t> outline; // of all of it but shadows
    int made = 0; // another number each time
  } slots[8]; // engine, fuel, handbrake, a gauge, the gear's frame, the H-pattern, its knob, up or down
  int count = 0;
  // solid(shape, x, y): how much of a pixel it covers. key: all of that but the layers.
  template <class F> const Slot &get(int slot, const string &key, int w, int h, const vector<Layer> &layers, F solid) {
    auto &s = slots[slot];
    if (s.key == key && s.layers == layers)
      return s;
    int far_ = 0;
    for (auto &l : layers)
      far_ = max(far_, l.aside);
    s.key = key, s.layers = layers, s.pieces.clear(), s.made = ++count;
    Mix mix;
    mix.clear(w + far_, h + far_);
    vector<float> cover(size_t(w) * h);
    s.outline.assign(cover.size(), 0);
    int drawn = -1;
    for (auto &l : layers) {
      for (int j = 0; j < h && drawn != l.shape; j++)
        for (int i = 0; i < w; i++)
          cover[size_t(j) * w + i] = float(clamp(solid(l.shape, i, j), 0., 1.));
      drawn = l.shape;
      if (!l.aside)
        for (size_t i = 0; i < cover.size(); i++)
          s.outline[i] = max(s.outline[i], uint8_t(cover[i] * 255 + .5f));
      for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
          mix.add(i + l.aside, j + l.aside, l.ink, cover[size_t(j) * w + i] * float(l.much));
    }
    s.pieces = mix.pieces();
    return s;
  }
} iconPictures;
// All icons and the gauge of a frame as one canvas, as they hardly ever change.
struct Plate {
  struct Part {
    const IconPictures::Slot *slot;
    int x, y, made;
    bool operator==(const Part &o) const { return slot == o.slot && x == o.x && y == o.y && made == o.made; }
  };
  vector<Part> parts, shown; // to draw; on the canvas, from its corner
  Slate slate;
  bool draw(const vise_draw_api_v1 *d, double alpha) {
    if (!slate.ready(d))
      return false;
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -x0, y1 = -y0;
    for (auto &p : parts)
      for (auto &n : p.slot->pieces)
        x0 = min(x0, p.x + n.x), y0 = min(y0, p.y + n.y), x1 = max(x1, p.x + n.x + n.w), y1 = max(y1, p.y + n.y + n.h);
    if (x1 <= x0)
      return true;
    auto now = parts;
    for (auto &p : now)
      p.x -= x0, p.y -= y0;
    if (!slate.id || !(now == shown)) {
      Mix mix;
      mix.clear(Mix::room(x1 - x0), Mix::room(y1 - y0));
      if (mix.w > 1024 || mix.h > 1024) // far apart
        return false;
      for (auto &p : now)
        for (auto &n : p.slot->pieces)
          for (int j = 0; j < n.h; j++)
            for (int i = 0; i < n.w; i++) {
              Tint k = 0;
              k.r = n.r, k.g = n.g, k.b = n.b;
              mix.add(p.x + n.x + i, p.y + n.y + j, k, n.a);
            }
      if (!slate.fill(d, mix))
        return false;
      shown = now;
    }
    return slate.draw(d, x0, y0, alpha);
  }
} plate;
