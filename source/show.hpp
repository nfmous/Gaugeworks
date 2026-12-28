// The big effects around the RPM line: flames, water, a rainbow and so on. Included once by
// hud.cpp. Each is worked out as light in a small picture of fixed size, so the cost is the
// same at every resolution, and it is a single picture for the overlay to draw. That is done
// on a thread of its own; the overlay only says what is going on and takes the last picture.
#pragma once
#include <emmintrin.h>
struct Show {
  static constexpr float T = 1.25f; // HUD units per dot of the picture
  static constexpr float Left = 34, Right = 40;
  struct Frame { // what it follows
    int style;
    double t;                  // time, faster with the pace
    double tip, whole, power;  // HUD units; the revs, 0 to 1
    double push, wind, kick;   // acceleration, -1 to 1; speed, 0 to 1; 1 right after a gear change
    double size, dt;
    bool still; // the pace is 0
    float radio = 0;    // how far the equalizer has gone over from the revs to the radio
    radio::Levels band{}; // and what plays there
    float force = 1;      // how much that moves the bars
  };
  struct Dot { // a spark, star or drop
    float x, y, vx, vy, fall, age, life, wide;
    __m128 ink;
    int star;
  };
  int w = 0, h = 0;
  float above = 0;
  vector<__m128> light;                    // column by column
  vector<__m128> ink;                      // the line's own color there
  vector<float> up, flat, u, in, tall, eta, speed;
  vector<Dot> dots;
  vector<uint8_t> rgba;
  vector<array<float, 256>> noise;
  float peak[64]{};
  __m128 fire[256], hue[256], jet[256];
  double owed = 0, wait = 0, chop = 0, bolt = 0;
  struct Arc { float x, y, X, Y, thick; };
  vector<Arc> arcs;
  uint32_t seed = 11;
  bool ready = false;
  uint32_t id = 0;
  int madeW = 0, madeH = 0;
  chrono::steady_clock::time_point again{};
  bool missing = false; // VISE has no picture left for it

  float any() { return (seed = seed * 1664525u + 1013904223u) / 4294967296.f; }
  static __m128 rgb(double r, double g, double b) { return _mm_setr_ps(float(r), float(g), float(b), 0); }
  static __m128 rgb(Tint k) { return rgb(k.r, k.g, k.b); }
  static __m128 times(__m128 k, float a) { return _mm_mul_ps(k, _mm_set1_ps(a)); }
  static float soft(float f) { return f <= 0 ? 0 : f >= 1 ? 1 : f * f * (3 - 2 * f); }
  float grain(float x, float y) const { return noise[int(y + 65536.f) & 255][int(x + 65536.f) & 255]; }
  void prepare() {
    if (ready)
      return;
    ready = true, noise.assign(256, {});
    // Smooth clouds that repeat, made of ever finer random dots.
    float most = 0, least = 1e9;
    for (int step : {32, 16, 8}) {
      vector<float> dot(size_t(256 / step) * (256 / step));
      const int n = 256 / step;
      for (auto &k : dot)
        k = any();
      for (int y = 0; y < 256; y++)
        for (int x = 0; x < 256; x++) {
          const int i = x / step, j = y / step;
          const float a = soft(float(x % step) / step), b = soft(float(y % step) / step);
          auto at = [&](int p, int q) { return dot[size_t(q % n) * n + p % n]; };
          noise[y][x] += (step / 32.f + .15f) * ((at(i, j) * (1 - a) + at(i + 1, j) * a) * (1 - b) + (at(i, j + 1) * (1 - a) + at(i + 1, j + 1) * a) * b);
        }
    }
    for (auto &row : noise)
      for (float k : row)
        most = max(most, k), least = min(least, k);
    for (auto &row : noise)
      for (float &k : row)
        k = (k - least) / (most - least);
    auto ramp = [](__m128 *to, initializer_list<array<double, 4>> stops) {
      for (int i = 0; i < 256; i++) {
        const double p = i / 255.;
        auto a = stops.begin(), b = a + 1;
        while (b + 1 != stops.end() && (*b)[0] < p)
          a++, b++;
        const double f = sat((p - (*a)[0]) / ((*b)[0] - (*a)[0]));
        to[i] = rgb((*a)[1] + ((*b)[1] - (*a)[1]) * f, (*a)[2] + ((*b)[2] - (*a)[2]) * f, (*a)[3] + ((*b)[3] - (*a)[3]) * f);
      }
    };
    ramp(fire, {{0, 0, 0, 0}, {.18, .45, .03, 0}, {.42, 1, .22, .01}, {.7, 1.15, .62, .08}, {1, 1.7, 1.35, .75}});
    ramp(jet, {{0, 0, 0, 0}, {.2, .16, .05, .5}, {.45, .1, .35, 1}, {.72, .25, .95, 1.3}, {1, 1.6, 1.75, 1.8}});
    for (int i = 0; i < 256; i++)
      hue[i] = rgb(Living::rainbow(i / 256.));
  }
  // ---- painting -------------------------------------------------------------
  float height(int i, int j) const { return above - (j + .5f) * T - up[i]; } // of a dot over the line
  int row(int i, float r) const { return int((above - up[i] - r) / T); }
  // Light around the line in its own colors. wide(i): how far; much(i): how bright.
  template <class A, class B> void halo(A wide, B much) {
    for (int i = 0; i < w; i++) {
      const float far_ = wide(i), side = u[i] < 0 ? -u[i] : u[i] > tipAt ? u[i] - tipAt : 0;
      if (far_ <= 1 || side >= far_)
        continue;
      const __m128 k = times(ink[i], much(i));
      for (int j = max(0, row(i, far_ / flat[i])), end = min(h - 1, row(i, -far_ / flat[i])); j <= end; j++) {
        const float r = height(i, j) * flat[i], d = (side > 0 ? sqrtf(r * r + side * side) : fabsf(r)) / far_;
        if (d < 1) {
          const float a = (1 - d) * (1 - d);
          light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], times(k, a * (.35f + .65f * a)));
        }
      }
    }
  }
  // A thin bright thread at height at(i) over the line.
  template <class F, class K> void strand(F at, K color, float thick, float glow, int from, int to) {
    for (int i = max(0, from); i < min(w, to); i++) {
      const float y = at(i), next = at(i + 1), slope = (next - y) / T, k = 1 / sqrtf(1 + slope * slope), reach = glow / k;
      const pair<__m128, float> c = color(i);
      if (c.second <= .01f)
        continue;
      for (int j = max(0, row(i, y + reach)), end = min(h - 1, row(i, y - reach)); j <= end; j++) {
        const float d = fabsf(height(i, j) - y) * k, a = max(0.f, 1 - d / glow), core = max(0.f, 1 - d / thick);
        light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], _mm_add_ps(times(c.first, c.second * a * a * .8f), _mm_set1_ps(c.second * core * .9f)));
      }
    }
  }
  void spot(float x, float y, float wide, __m128 k, int star) {
    const float cx = (x + Left) / T, cy = (above - y) / T, r = wide / T, reach = star ? r * 2.6f : r;
    for (int i = max(0, int(cx - reach)); i <= min(w - 1, int(cx + reach + 1)); i++)
      for (int j = max(0, int(cy - reach)); j <= min(h - 1, int(cy + reach + 1)); j++) {
        const float a = fabsf(i + .5f - cx), b = fabsf(j + .5f - cy), d = sqrtf(a * a + b * b);
        float much = clamp(1.3f - d / r, 0.f, 1.f);
        if (star) // four long rays
          much = max(much, max(0.f, 1 - max(a, b) / reach) * max(0.f, 1 - min(a, b) / (.45f * r + .35f)));
        if (much > 0)
          light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], times(k, much));
      }
  }
  float tipAt = 0;
  float lineAt(float x) const { return up[clamp(int((x + Left) / T), 0, w - 1)]; }
  __m128 inkAt(float x) const { return ink[clamp(int((x + Left) / T), 0, w - 1)]; }
  template <class F> void spawn(double each, double dt, F make) {
    owed = min(6., owed + each * dt);
    for (; owed >= 1; owed--)
      if (dots.size() < 90)
        dots.push_back(make());
  }
  void move(float dt) {
    for (auto &p : dots)
      p.age += dt, p.vy -= p.fall * dt, p.x += p.vx * dt, p.y += p.vy * dt;
    dots.erase(remove_if(dots.begin(), dots.end(), [](const Dot &p) { return p.age >= p.life; }), dots.end());
    for (auto &p : dots) {
      const float left = 1 - p.age / p.life;
      spot(p.x, p.y, p.wide * (.45f + .55f * left), times(p.ink, min(1.f, 2.2f * left)), p.star);
    }
  }
  // ---- the effects ----------------------------------------------------------
  void neon(const Frame &f) { // two strands of plasma wound around the line, and pulses that race along it
    const float t = float(f.t), s = float(f.size), p = float(f.power);
    auto pulse = [&](int i) {
      const float k = u[i] / 95 - t * 1.7f, part = k - floorf(k);
      return part * part * part * part * part * part * soft((1 - part) * 7) * 1.5f;
    };
    halo([&](int i) { return s * (13 + 9 * p + 20 * pulse(i)); }, [&](int i) { return .75f + .9f * pulse(i); });
    for (int n = 0; n < 2; n++) {
      const float turn = n * 3.1416f;
      strand([&](int i) {
               i = min(i, w - 1);
               return in[i] * s * (10 + 11 * p) * sinf(u[i] * .085f - t * 7 + turn) * (.55f + .75f * grain(u[i] * .8f - t * 60, 40.f + 90 * n));
             },
             [&](int i) { return make_pair(ink[i], in[i] * (.85f + .5f * cosf(u[i] * .085f - t * 7 + turn))); }, 1.5f, 6.5f * sqrtf(s), 0, w);
    }
    spawn(26 * f.size * (.4 + f.power), f.dt, [&] {
      const float x = tipAt * any();
      return Dot{x, lineAt(x), 30 + 90 * any(), (any() - .5f) * 90 * s, 0, 0, .35f + .4f * any(), 1.5f, _mm_add_ps(times(inkAt(x), .9f), _mm_set1_ps(.25f)), 0};
    });
  }
  void liquid(const Frame &f) { // water in waves: thrown about by the car, with splashes and drips
    const float t = float(f.t), s = float(f.size), p = float(f.power);
    if (int(eta.size()) != w)
      eta.assign(w, 0.f), speed.assign(w, 0.f);
    auto plop = [&](float x, float much, float wide) {
      for (int i = 0; i < w; i++) {
        const float d = (u[i] - x) / wide;
        speed[i] += much * expf(-d * d);
      }
    };
    chop -= f.dt;
    if (chop <= 0)
      chop = .10 + .22 * any(), plop(tipAt * any(), (any() < .5f ? -1 : 1) * (70 + 150 * p), 7 + 9 * any());
    if (f.kick > .9)
      plop(tipAt, 420, 16), plop(0, 300, 16);
    for (int step = 0; step < min(5, max(1, int(f.dt * 120 + .5))); step++) {
      const float each = 1 / 120.f, last = max(1.f, tipAt);
      for (int i = 0; i < w; i++) {
        const float a = eta[max(0, i - 1)], b = eta[min(w - 1, i + 1)], want = in[i] * float(-f.push) * 17 * (u[i] / last * 2 - 1);
        speed[i] += each * (5200 * (a + b - 2 * eta[i]) + 60 * (want - eta[i]) - 2.6f * speed[i]);
      }
      for (int i = 0; i < w; i++)
        eta[i] = clamp(eta[i] + each * speed[i], -18.f, 30.f);
    }
    halo([&](int) { return 15 * s; }, [&](int) { return .5f; });
    for (int i = 0; i < w; i++) {
      const float top = tall[i] = in[i] * s * max(1.5f, 9 + 8 * p + eta[i]);
      if (in[i] <= .02f)
        continue;
      for (int j = max(0, row(i, top + T)), end = min(h - 1, row(i, -2)); j <= end; j++) {
        const float r = height(i, j), depth = top - r, edge = clamp(depth / T + .5f, 0.f, 1.f);
        const float web = 1 - fabsf(grain(u[i] * 1.6f + t * 14, r * 2.4f - t * 22) * 2 - 1), shine = web * web * web * web; // light on the bottom of a pool
        const float crest = max(0.f, 1 - fabsf(depth - 1) / 1.8f), much = edge * (.55f + .30f * min(1.f, r / max(1.f, top)) + .35f * shine);
        light[size_t(i) * h + j] = _mm_add_ps(times(light[size_t(i) * h + j], 1 - edge * .7f), _mm_add_ps(times(ink[i], much), _mm_set1_ps(edge * (.75f * crest + .22f * shine))));
      }
      if (i % 3 == int(any() * 3) && speed[i] > 95 && any() < .05f && dots.size() < 80 && u[i] < tipAt)
        dots.push_back({u[i], up[i] + top, (any() - .5f) * 70 - float(f.push) * 50, (speed[i] * .55f + 40 * any()) * sqrtf(s), 260, 0, .8f, 1.4f + 1.3f * any(), _mm_add_ps(times(ink[i], .85f), _mm_set1_ps(.15f)), 0});
    }
    for (int n = 0; n < int(tipAt / 19); n++) { // drips that swell, stretch and let go
      const float own = n * .618034f - floorf(n * .618034f), x = 10 + n * 19 + 7 * own, age = t * (.35f + .3f * own) + own * 7, part = age - floorf(age);
      if (x > tipAt - 3)
        continue;
      const float base = lineAt(x), reach = s * (5 + 12 * own) * soft(min(1.f, part / .55f)) * (part < .55f ? 1 : max(0.f, 1 - (part - .55f) / .12f));
      for (float y = 0; y < reach; y += T)
        spot(x, base - y, 2.7f - 1.2f * y / max(1.f, reach), times(inkAt(x), .5f), 0);
      const float fell = part < .55f ? 0 : part - .55f;
      spot(x, base - (part < .55f ? reach : s * (5 + 12 * own) + 190 * fell * fell), 2.5f, times(_mm_add_ps(times(inkAt(x), .85f), _mm_set1_ps(.15f)), 1 - fell / .45f), 0);
    }
  }
  void rainbow(const Frame &f) { // a road in seven colors that waves behind the tip, and stars
    const float t = float(f.t), s = float(f.size), p = float(f.power);
    halo([&](int) { return 20 * s; }, [&](int) { return .55f; });
    for (int i = 0; i < w; i++) {
      if (in[i] <= .02f)
        continue;
      const float along = clamp(u[i] / max(1.f, tipAt), 0.f, 1.f), H = in[i] * s * (15 + 17 * p) * (.35f + .65f * along),
                  middle = H * .36f + s * (1.15f - .6f * along) * (6 * sinf(u[i] * .05f + t * 4.6f) + 3 * sinf(u[i] * .117f + t * 7.3f));
      for (int j = max(0, row(i, middle + H / 2 + T)), end = min(h - 1, row(i, middle - H / 2 - T)); j <= end; j++) {
        const float v = (height(i, j) - middle) / H + .5f, edge = clamp(min(v, 1 - v) * H / T + .5f, 0.f, 1.f);
        const float band = clamp(v, 0.f, .9999f) * 7, step = floorf(band) + soft(clamp((band - floorf(band) - .5f) * 3 + .5f, 0.f, 1.f)) - .5f;
        const float sheen = .72f + .55f * powf(grain(u[i] * .9f - t * 95, v * 26), 2) + .5f * max(0.f, 1 - fabsf(along * 1.5f - .25f - (t * .55f - floorf(t * .55f)) * 1.5f) * 9);
        light[size_t(i) * h + j] = _mm_add_ps(times(light[size_t(i) * h + j], 1 - edge), times(hue[int((1 - (step + .5f) / 7) * .86f * 255) & 255], edge * sheen * .92f));
      }
    }
    spawn(34 * f.size * (.35 + f.power), f.dt, [&] {
      const float x = tipAt * (any() < .4f ? 1 : any());
      return Dot{x, lineAt(x) + s * 22 * (any() - .15f), -30 - 110 * any(), (any() - .3f) * 60 * s, 25, 0, .5f + .6f * any(), 1.5f + 1.7f * any(), _mm_add_ps(times(hue[int(any() * 255)], .5f), _mm_set1_ps(.75f)), 1};
    });
  }
  static constexpr float Over = .5f; // how far over the usual height a bar may go
  static float pushed(float high) { return high <= 1 ? high : 1 + Over * (1 - expf((1 - high) / Over)); }
  void bars(const Frame &f) { // an equalizer: of the radio, or one that jumps with the revs
    const float t = float(f.t), s = float(f.size), p = float(f.power), on = f.radio, deep = (f.band[1] + f.band[2] + f.band[3] + f.band[4]) / 4,
                beat = powf(.5f + .5f * sinf(t * 12.5f), 3) * (1 - on) + deep * deep * deep * on;
    const int count = max(1, min(64, int(ceilf(tipAt / 8.75f))));
    halo([&](int) { return 13 * s; }, [&](int) { return .55f + .5f * beat; });
    constexpr float Wide = 8.75f, Tall = 5;
    for (int n = 0; n * Wide < tipAt && n < 64; n++) {
      const float own = grain(n * 23.f, t * 46 + n * 9), all = n * Wide / max(1.f, tipAt);
      float want = s * (8 + 48 * p) * clamp(.15f + 1.15f * (own - .22f) + .35f * beat * (1 - all) + .3f * float(f.kick), .06f, 1.f);
      if (on > 0) { // the loudest of the tones this bar stands for, or between two of them
        const float a = float(n) * radio::Bands / count, b = float(n + 1) * radio::Bands / count;
        float high = 0;
        for (int k = int(a); k < min(radio::Bands, max(int(a) + 1, int(b))); k++)
          high = max(high, f.band[k]);
        if (count > radio::Bands && int(a) + 1 < radio::Bands)
          high += (f.band[int(a) + 1] - high) * (a - floorf(a));
        want += (s * 56 * max(.05f, pushed(high * f.force)) - want) * on;
      }
      peak[n] = max(want, peak[n] - float(f.dt) * 55 * s);
      const float base = lineAt(n * Wide + Wide / 2);
      for (int i = max(0, int((n * Wide + Left) / T)); i < w && u[i] < min(tipAt, n * Wide + Wide - 2); i++) {
        for (int j = max(0, int((above - base - peak[n] - 6) / T)), end = min(h - 1, int((above - base + .4f * want) / T)); j <= end; j++) {
          const float r = above - (j + .5f) * T - base, y = r < 0 ? -r * 2.5f : r, part = y / Tall - floorf(y / Tall), high = min(1.f, y / (44 * s));
          float much = y < want && part < .7f ? 1.f : 0.f;
          if (r > 0 && y > peak[n] && y < peak[n] + 2)
            much = 1.5f;
          if (much) {
            const __m128 k = _mm_add_ps(times(theme[0], max(0.f, 1 - 2 * high)), _mm_add_ps(times(theme[1], 1 - fabsf(2 * high - 1)), times(theme[2], max(0.f, 2 * high - 1))));
            light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], times(k, much * (r < 0 ? .28f : .85f + .4f * beat)));
          }
        }
      }
    }
  }
  void aurora(const Frame &f) { // tall curtains of light
    const float t = float(f.t), s = float(f.size), p = float(f.power);
    halo([&](int) { return 16 * s; }, [&](int) { return .55f; });
    const float tallest = s * (38 + 32 * p);
    for (int n = 0; n < 2; n++)
      for (int i = 0; i < w; i++) {
        const float x = u[i] + 14 * sinf(u[i] * .021f + t * (.8f + .5f * n) + n * 2), ray = grain(x * 3.1f + t * 9, 30.f + 100 * n + t * 13), veil = grain(x * .75f - t * (15 + 9 * n), 80.f + 70 * n + t * 6);
        const float much = in[i] * (.35f + .9f * ray) * soft((veil - .22f) * 2) * 1.45f;
        if (much <= .02f)
          continue;
        const float H = tallest * (.45f + .75f * veil), foot = n * 7 * s + 4 * sinf(u[i] * .06f - t * 2 + n * 3);
        for (int j = max(0, row(i, foot + H)), end = min(h - 1, row(i, foot - 3)); j <= end; j++) {
          const float v = (height(i, j) - foot) / H, a = v < 0 ? 1 + v * H / 3 : (1 - v) * (1 - v);
          const __m128 k = _mm_add_ps(times(theme[0], max(0.f, 1 - 1.8f * max(0.f, v))), _mm_add_ps(times(theme[1], .7f * min(1.f, 2 * max(0.f, v))), times(theme[2], max(0.f, 2 * v - .5f))));
          light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], times(k, a * much));
        }
      }
    spawn(12 * f.size, f.dt, [&] {
      const float x = tipAt * any();
      return Dot{x, lineAt(x) + s * 45 * any(), 0, 5, 0, 0, .7f + .6f * any(), 1.3f, _mm_set1_ps(.8f), 1};
    });
  }
  void inferno(const Frame &f) { // the line is on fire, and the wind of driving bends the flames
    const float t = float(f.t), s = float(f.size), p = float(f.power), lean = .15f + .75f * float(f.wind) + .5f * float(f.push);
    halo([&](int) { return s * (16 + 8 * p); }, [&](int i) { return .55f + .35f * grain(u[i], t * 90); });
    for (int i = 0; i < w; i++)
      tall[i] = in[i] * s * (20 + 38 * p) * (1 + .5f * float(f.kick)) * (.3f + 1.05f * grain(u[i] * 1.5f + t * 25, t * 75));
    const float most = s * 87;
    for (int i = 0; i < w; i++)
      for (int j = max(0, row(i, min(most, above))), end = min(h - 1, row(i, -4)); j <= end; j++) {
        const float r = height(i, j);
        const int from = i + int(lean * max(0.f, r) / T);
        const float H = from < w ? tall[from] : 0;
        if (H <= 1 || r > H * 1.5f)
          continue;
        const float x = u[i] + lean * r, lick = grain(x * 2.3f, r * 1.25f - t * 165) - .5f, v = r < 0 ? -r * .22f : r / H;
        const float heat = (1 - v) * 1.02f + lick * 1.5f * min(1.f, .2f + v * 1.6f);
        if (heat > .02f)
          light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], fire[min(255, int(heat * 235))]);
      }
    spawn(38 * f.size * (.3 + f.power), f.dt, [&] {
      const float x = tipAt * any();
      return Dot{x, lineAt(x) + 8, -20 - 120 * float(f.wind) * any() + 26 * (any() - .5f), (45 + 70 * any()) * sqrtf(s), -30, 0, .5f + .7f * any(), 1.1f + .8f * any(), rgb(1.3, .62, .12), 0};
    });
  }
  void police(const Frame &f) { // two lamps with beams that sweep around. Never faster than 3 a second.
    const float t = float(min(f.t, 1e9)), s = float(f.size), turn = sinf(t * 5.65f);
    const __m128 red = rgb(1, .05, .1), blue = rgb(.1, .28, 1);
    halo([&](int) { return 18 * s; }, [&](int) { return 1.f; });
    for (int n = 0; n < 2; n++) {
      const float x = tipAt * (n ? .8f : .2f), y = lineAt(x) + 3, much = soft(.5f + (n ? -.8f : .8f) * turn), angle = t * 4.4f + n * 1.57f, a = cosf(angle), b = sinf(angle) * .5f,
                  R = s * (50 + 26 * float(f.power));
      const __m128 k = n ? blue : red;
      for (int i = max(0, int((x - R + Left) / T)); i < min(w, int((x + R + Left) / T)); i++)
        for (int j = 0; j < h; j++) {
          const float dx = u[i] - x, dy = above - (j + .5f) * T - y, d2 = dx * dx + dy * dy;
          if (d2 >= R * R)
            continue;
          const float d = sqrtf(d2) + .01f, fade = 1 - d / R, dot = fabsf(dx * a + dy * b) / d;
          const float glow = fade * fade * fade * 1.25f * much, beam = dot * dot, sharp = beam * beam * beam * beam;
          light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], _mm_add_ps(times(k, glow + sharp * sharp * fade * (.25f + .85f * much)), _mm_set1_ps(max(0.f, 1 - d / (7 * s)) * much)));
        }
    }
  }
  void streak(float x, float y, float X, float Y, __m128 k, float thick, float glow) { // a straight piece of a bolt
    const float ax = (x + Left) / T, ay = (above - y) / T, bx = (X + Left) / T, by = (above - Y) / T, dx = bx - ax, dy = by - ay, long_ = max(.01f, dx * dx + dy * dy), R = glow / T, core = thick / T;
    for (int i = max(0, int(min(ax, bx) - R)); i <= min(w - 1, int(max(ax, bx) + R)); i++)
      for (int j = max(0, int(min(ay, by) - R)); j <= min(h - 1, int(max(ay, by) + R)); j++) {
        const float px = i + .5f - ax, py = j + .5f - ay, on = clamp((px * dx + py * dy) / long_, 0.f, 1.f), ex = px - on * dx, ey = py - on * dy, d2 = ex * ex + ey * ey;
        if (d2 >= R * R)
          continue;
        const float d = sqrtf(d2), a = 1 - d / R, c = clamp(1.4f - d / core, 0.f, 1.f);
        __m128 &to = light[size_t(i) * h + j]; // the brighter one counts, so joints do not show
        to = _mm_max_ps(to, _mm_add_ps(times(k, a * a * .75f), _mm_set1_ps(1.5f * c)));
      }
  }
  void lightning(const Frame &f) { // bolts that jump along the line and out of it, with side arms
    const float s = float(f.size), p = float(f.power);
    bolt -= f.still ? 0 : f.dt;
    if (bolt <= 0) {
      bolt = .05 + .07 * any();
      arcs.clear();
      auto shoot = [&](float x, float y, float X, float Y, int parts, float rough, float thick, bool arms) {
        const float dx = X - x, dy = Y - y, n = max(1.f, sqrtf(dx * dx + dy * dy));
        float px = x, py = y;
        for (int k = 1; k <= parts; k++) {
          const float at = float(k) / parts, off = k == parts ? 0 : (any() - .5f) * 2 * rough;
          const float qx = x + dx * at - dy / n * off, qy = y + dy * at + dx / n * off;
          arcs.push_back({px, py, qx, qy, thick});
          if (arms && any() < .28f) {
            const float turn = (any() - .5f) * 26 * s, far_ = (9 + 15 * any()) * s, mx = qx + turn * .6f, my = qy + far_ * (qy < y ? -.55f : .55f);
            arcs.push_back({qx, qy, mx, my, thick * .7f}), arcs.push_back({mx, my, mx + turn * (any() - .1f), my + far_ * (qy < y ? -.4f : .5f), thick * .5f});
          }
          px = qx, py = qy;
        }
      };
      const int leaps = 1 + (any() < .35f + .5f * p);
      for (int n = 0; n < leaps; n++) { // an arch from one place on the line to another
        const float wide = min(tipAt, 60 + 90 * any()), a = (tipAt - wide) * any(), b = a + wide, high = s * (16 + 26 * any()) * (any() < .22f ? -.4f : 1), m = (a + b) / 2 + (any() - .5f) * wide * .4f;
        shoot(a, lineAt(a), m, lineAt(m) + high, 5, 6 * s, 1.5f, true), shoot(m, lineAt(m) + high, b, lineAt(b), 5, 6 * s, 1.5f, true);
      }
      if (any() < .25f + .65f * p) { // and one into the air, mostly at the tip
        const float a = any() < .6f ? tipAt : tipAt * any();
        shoot(a, lineAt(a), a + (any() - .6f) * 60 * s, lineAt(a) + s * (42 + 26 * any()), 7, 6 * s, 1.7f, true);
      }
      for (int k = 0; k < 4; k++)
        if (dots.size() < 80)
          dots.push_back({tipAt, lineAt(tipAt), (any() - .6f) * 220, 30 + 110 * any(), 300, 0, .25f + .3f * any(), 1.2f, _mm_add_ps(times(theme[k % 3], .7f), _mm_set1_ps(.5f)), 0});
    }
    halo([&](int) { return s * (15 + 9 * p); }, [&](int i) { return .5f + .6f * grain(u[i] * 2 + float(f.t) * 120, 9); });
    for (auto &a : arcs)
      streak(a.x, a.y, a.X, a.Y, _mm_add_ps(times(inkAt((a.x + a.X) / 2), .75f), rgb(.12, .2, .45)), a.thick, 8.5f * sqrtf(s));
  }
  void nitro(const Frame &f) { // the tip is a burning jet, its flame trails over the whole line
    const float t = float(f.t), s = float(f.size), p = float(f.power), hard = p + .35f * max(0.f, float(f.push)) + .5f * float(f.kick), head = s * (9 + 12 * hard);
    const float end = tipAt, long_ = max(30.f, min(tipAt + 20, 90 + 190 * hard));
    halo([&](int) { return 12 * s; }, [&](int) { return .6f; });
    for (int i = 0; i < w; i++) {
      const float back = (end - u[i]) / long_;
      if (back > 1 || u[i] > end + head || u[i] < -Left + 2)
        continue;
      const float W = back < 0 ? head * sqrtf(max(0.f, 1 - back * back * long_ * long_ / (head * head))) : head * powf(1 - back, .8f) * (.75f + .5f * grain(u[i] * 1.6f + t * 210, 20));
      if (W <= .5f)
        continue;
      const float shock = back > 0 ? powf(.5f + .5f * cosf((end - u[i]) * .3f - t * 3), 5) * (1 - back) : 0, wag = back > 0 ? back * 9 * s * (grain(u[i] * .9f + t * 150, 120) - .5f) * 2 : 0;
      for (int j = max(0, row(i, wag + W * 1.3f)), last = min(h - 1, row(i, wag - W * 1.3f)); j <= last; j++) {
        const float r = height(i, j) - wag, v = fabsf(r) / W, lick = grain(u[i] * 1.9f + t * 260, r * 3.5f + 60) - .5f;
        const float heat = (1 - v) * (1.35f - .6f * max(0.f, back)) + lick * 1.1f * min(1.f, v + max(0.f, back)) + shock * max(0.f, 1 - v * 2.2f) * .7f;
        if (heat > .02f)
          light[size_t(i) * h + j] = _mm_add_ps(light[size_t(i) * h + j], jet[min(255, int(heat * 230))]);
      }
    }
    spawn(60 * f.size * (.2 + f.power), f.dt, [&] {
      return Dot{end, lineAt(end) + (any() - .5f) * head, -160 - 260 * any(), (any() - .5f) * 90 * s, 0, 0, .3f + .4f * any(), 1.1f + .7f * any(), any() < .3f ? rgb(1.3, .75, .3) : rgb(.45, .95, 1.4), 0};
    });
  }
  __m128 theme[3];
  // ---- a frame --------------------------------------------------------------
  Frame made{};
  // On the overlay's thread: all that depends on settings and on what the car does.
  void stage(const Curve &c, const Frame &f) {
    if (f.style != made.style)
      dots.clear(), eta.clear(), arcs.clear(), bolt = 0;
    made = f;
    above = float(34 + 46 * f.size);
    if (f.style == ColorCycle && f.force > 1) // room for bars that go higher
      above += float(56 * f.size) * (pushed(f.force) - 1);
    w = int((f.whole + Left + Right) / T), h = int((above + 18 + 18 * f.size) / T);
    tipAt = float(f.tip);
    up.resize(w), flat.resize(w), u.resize(w), in.resize(w), ink.resize(w), tall.resize(w);
    const Gradient own = colors();
    theme[0] = rgb(own.start), theme[1] = rgb(own.middle), theme[2] = rgb(own.end);
    for (int i = 0; i < w; i++) {
      u[i] = (i + .5f) * T - Left;
      const double at = clamp(double(u[i]), 0., f.whole);
      if (i % 2 == 0 || i == w - 1)
        up[i] = float(c.up(at));
      ink[i] = rgb(living(at, f.whole));
    }
    for (int i = 1; i < w - 1; i += 2)
      up[i] = (up[i - 1] + up[i + 1]) / 2;
  }
  void paint() {
    const Frame &f = made;
    prepare();
    light.assign(size_t(w) * h, _mm_setzero_ps());
    for (int i = 0; i < w; i++) {
      in[i] = soft(min(u[i] / 9 + .35f, (tipAt - u[i]) / 7 + .4f));
      const float slope = (up[min(w - 1, i + 1)] - up[max(0, i - 1)]) / (2 * T);
      flat[i] = 1 / sqrtf(1 + slope * slope);
    }
    if (tipAt > 2)
      switch (f.style) {
      case FlowingColors: neon(f); break;
      case LiquidColors: liquid(f); break;
      case RainbowRoad: rainbow(f); break;
      case ColorCycle: bars(f); break;
      case Aurora: aurora(f); break;
      case Embers: inferno(f); break;
      case PoliceLights: police(f); break;
      case Lightning: lightning(f); break;
      case Nitro: nitro(f); break;
      }
    move(float(f.dt));
    develop();
  }
  // Light becomes color and opacity. What is brighter than bright turns white.
  void develop() {
    rgba.resize(size_t(w) * h * 4);
    for (int i = 0; i < w; i++) {
      const float side = soft(min(i, w - 1 - i) / (made.style == PoliceLights ? 26.f : 10.f));
      for (int j = 0; j < h; j++) {
        const __m128 k = times(light[size_t(i) * h + j], side * min(1.f, min(j / 8.f, (h - 1 - j) / (made.style == PoliceLights ? 18.f : 8.f))));
        const float most = _mm_cvtss_f32(_mm_max_ss(_mm_max_ss(k, _mm_shuffle_ps(k, k, 1)), _mm_shuffle_ps(k, k, 2)));
        uint8_t *to = &rgba[(size_t(j) * w + i) * 4];
        if (most < .004f) {
          memset(to, 0, 4);
          continue;
        }
        const float white = most > 1 ? min(.9f, (most - 1) * .6f) : 0;
        const __m128 pure = _mm_add_ps(times(k, 255 * (1 - white) / most), _mm_set1_ps(255 * white));
        const __m128i n = _mm_cvtps_epi32(pure);
        const int all = _mm_cvtsi128_si32(_mm_packus_epi16(_mm_packs_epi32(n, n), n));
        memcpy(to, &all, 3);
        to[3] = uint8_t(min(1.f, most) * 255 + .5f);
      }
    }
  }
  // ---- the thread -----------------------------------------------------------
  enum { Idle, Busy, Done }; // while Busy all above is the thread's, otherwise the overlay's
  atomic<int> state{Idle};
  atomic<bool> quit{false};
  HANDLE thread = nullptr, go = nullptr;
  bool alone = false; // without the thread, for tests
  static DWORD WINAPI run(void *me) {
    auto &s = *static_cast<Show *>(me);
    while (WaitForSingleObject(s.go, INFINITE) == WAIT_OBJECT_0 && !s.quit)
      if (s.state == Busy)
        s.paint(), s.state = Done;
    return 0;
  }
  bool begin() {
    if (alone) {
      paint(), state = Done;
      return true;
    }
    if (!go)
      go = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (go && !thread)
      thread = CreateThread(nullptr, 0, run, this, 0, nullptr);
    if (!thread)
      return false;
    state = Busy;
    SetEvent(go);
    return true;
  }
  void stop() {
    if (thread) {
      quit = true, SetEvent(go);
      WaitForSingleObject(thread, 2000);
      CloseHandle(thread), thread = nullptr;
    }
    if (go)
      CloseHandle(go), go = nullptr;
    quit = false, state = Idle;
  }
  float shownAbove = 0;
  int shownStyle = 0;
  void close(const vise_draw_api_v1 *d) {
    if (id)
      d->destroy_canvas(d->ctx, id);
    id = 0;
  }
  // x, y: pixels of the line's start on its base. z: pixels per HUD unit.
  void draw(const vise_draw_api_v1 *d, const Curve &c, Frame f, double x, double y, double z, double alpha) {
    if (!f.style || f.size <= 0) {
      close(d), missing = false;
      return;
    }
    const auto now = chrono::steady_clock::now();
    if (!Label::supported(d) || now < again) {
      missing = true;
      return;
    }
    static const int none = d->draw_canvas(d->ctx, UINT32_MAX, 0, 0, 1, 1, 0, 0, 0, 0);
    wait += f.dt;
    bool ok = true;
    auto take = [&] {
      if (state != Done)
        return;
      if (!id || w != madeW || h != madeH)
        close(d), id = d->create_canvas(d->ctx, w, h), madeW = w, madeH = h;
      ok = id && d->update_canvas(d->ctx, id, rgba.data(), rgba.size(), w * 4) != d->update_canvas(d->ctx, UINT32_MAX, rgba.data(), rgba.size(), w * 4);
      shownAbove = above, shownStyle = made.style, state = Idle;
    };
    take();
    if (ok && state == Idle && (!id || wait >= 1 / 75.)) { // more often than that nobody can see
      f.dt = min(wait, .1), wait = 0;
      stage(c, f);
      ok = begin();
      if (alone)
        take();
    }
    if (ok && id && shownStyle == f.style)
      ok = d->draw_canvas(d->ctx, id, float(x - Left * z), float(y - shownAbove * z), float(madeW * T * z), float(madeH * T * z), 1, 1, 1, float(alpha)) != none;
    if (!ok)
      close(d), again = now + chrono::seconds(10);
    missing = !ok;
  }
} show;
