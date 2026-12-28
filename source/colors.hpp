// Colors that move along the RPM line. Included once by hud.cpp. Every style is a formula of
// the place and the time, worked out once a frame for a fixed number of points, with
// even steps between them, so it costs about the same at every resolution.
#pragma once
enum ColorMoves { StillColors, FlowingColors, LiquidColors, RainbowRoad, ColorCycle, Aurora, Embers, PoliceLights, Lightning, Nitro, ColorMoveCount };
struct Living {
  static constexpr double Tau = 6.283185307, Cell = 2; // HUD units between two points
  Gradient own{0, 0, 0, 0, 1, 2};
  vector<Tint> cells;
  double reach = 1; // how much of the line is filled
  // Around the theme's three colors and back to the first, so there is no seam.
  Tint ring(double p) const {
    p = (p - floor(p)) * 3;
    const int n = min(2, int(p));
    const double f = p - n, soft = f * f * (3 - 2 * f);
    return n == 0 ? mix(own.start, own.middle, soft) : n == 1 ? mix(own.middle, own.end, soft) : mix(own.end, own.start, soft);
  }
  static Tint rainbow(double p) {
    static constexpr int hues[] = {0xff3b4e, 0xff9a2e, 0xffe945, 0x3df56b, 0x35d6ff, 0x5a6bff, 0xd44dff};
    constexpr int count = size(hues);
    p = (p - floor(p)) * count;
    const int n = min(count - 1, int(p));
    return mix(hues[n], hues[(n + 1) % count], p - n);
  }
  static double wave(double p) { return sin(Tau * p); }
  static double smooth(double f) { return f * f * (3 - 2 * f); }
  static Tint dim(Tint k, double by) { return mix(0, k, by); }
  // x: along the line, 0 to 1. t: time, faster with the pace. tilt: how far a liquid is pushed aside.
  Tint at(int style, double x, double t, double span, double shine, double tilt) const {
    const double p = x / span;
    switch (style) {
    case FlowingColors: return ring(p - t * .3);
    case LiquidColors: {
      // Big slow swells with small ones on them. The colors stay in pools with soft edges.
      const double swell = .20 * wave(p * .7 - t * .13) + .12 * wave(p * 1.3 + t * .19 + .2) + .04 * wave(p * 2.3 - t * .31 + .4);
      const double q = (p * .7 + swell + t * .07 + tilt * .35) * 3, pool = floor(q) + smooth(q - floor(q));
      const double light = pow(.5 + .5 * wave(p * .9 + swell * 1.6 - t * .23 + tilt * .5), 6);
      return mix(ring(pool / 3), 0xffffff, .8 * shine * light);
    }
    case RainbowRoad: {
      const double tile = floor(x * 26), across = x * 26 - tile, own = tile * .618034 - floor(tile * .618034); // stars, each in its own time
      const double star = pow(.5 + .5 * wave(t * .8 + own), 16) * pow(4 * across * (1 - across), 3);
      return mix(rainbow(p - t * .4), 0xffffff, min(1., 1.6 * shine) * star);
    }
    case ColorCycle: return ring(t * .16 - p * .12);
    case Aurora: { // curtains that light up and fade over slowly drifting colors
      const double drift = .5 * p + .12 * wave(p * .9 + t * .11) - t * .05;
      const double curtain = (.5 + .5 * wave(p * 2.3 - t * .21 + .3 * wave(p * .7 + t * .09))) * (.75 + .25 * wave(p * 3.7 + t * .33));
      return mix(dim(ring(drift), .7 + .3 * sat(curtain * 1.6)), 0xffffff, .5 * shine * pow(sat(curtain), 3));
    }
    case Embers: { // glowing coals, from nearly out to white hot
      const double heat = sat(.5 + .26 * wave(p * 1.3 - t * .37) + .17 * wave(p * 2.9 + t * .53 + .3) + .10 * wave(p * 5.3 - t * .89 + .6));
      const Tint k = heat < .45 ? mix(0x7a1206, 0xf0410f, heat / .45) : mix(0xf0410f, 0xffb52e, (heat - .45) / .55);
      return mix(k, 0xfff3c4, shine * smooth(sat((heat - .6) / .4)));
    }
    case Lightning: { // nearly white, with flashes of the theme
      const double flash = pow(.5 + .5 * wave(p * 2.3 - t * 1.3 + .25 * wave(p * 5.7 + t * 1.7)), 3);
      return mix(ring(p * .5 - t * .2), 0xffffff, .25 + .7 * flash);
    }
    case Nitro: { // hotter toward the tip
      const double heat = sat(x * 1.1 + .12 * wave(p * 3.1 + t * 2.7) + .08 * wave(p * 7.3 + t * 4.1));
      return heat < .5 ? mix(0x3a1cff, 0x18a8ff, heat * 2) : mix(0x18a8ff, 0xf0feff, heat * 2 - 1);
    }
    default: { // red and blue take turns, softly
      const double turn = wave(t * .9), side = smooth(sat(.5 + 9 * (x / max(.01, reach) - .5)));
      const double red = .22 + .78 * smooth(sat(.5 + turn)), blue = .22 + .78 * smooth(sat(.5 - turn));
      return mix(mix(dim(0xff2338, red), dim(0x2a5bff, blue), side), 0xffffff, .45 * shine * pow(abs(turn), 6) * (turn > 0 ? 1 - side : side));
    }
    }
  }
  // whole: the line's length. Off: nothing to work out.
  void make(const Gradient &theme, double whole, double t, double tilt) {
    own = theme;
    cells.clear();
    const int style = int(V(ColorMove)), count = style ? int(ceil(whole / Cell)) + 1 : 0;
    for (int n = 0; n < count; n++)
      cells.push_back(at(style, min(1., n * Cell / whole), V(ColorBack) ? -t : t, V(ColorSpan), .7, tilt));
  }
  Tint operator()(double u, double whole) const {
    if (cells.empty())
      return own(u / whole);
    const double p = clamp(u / Cell, 0., double(cells.size() - 1));
    const size_t n = size_t(p);
    return n + 1 < cells.size() ? mix(cells[n], cells[n + 1], p - n) : cells[n];
  }
} living;
