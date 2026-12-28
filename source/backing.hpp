// The background that grows off every element, in two kinds. Soft: a shadow, dark at the letters
// and gone further out, so nothing has an edge. Solid: a few pixels are a border around each
// letter, icon and line; larger, they run into each other, and in the end they are one rounded box.
// Included once by hud.cpp, before label.hpp. While the elements are drawn they leave their
// outlines here. On a thread of its own these become a picture, but only when one changed.
#pragma once
bool canCanvas(const vise_draw_api_v1 *d); // Label::supported
struct Backing {
  static constexpr double Single = 8, Boxed = 24; // up to this each on its own; from this on one box
  static constexpr double Round = 16;             // the box's corners, HUD units
  struct Dab { // a picture of an element: how solid each pixel is
    const vector<uint8_t> *cover;
    int made, x, y, w, h;
    bool operator==(const Dab &o) const { return cover == o.cover && made == o.made && x == o.x && y == o.y && w == o.w && h == o.h; }
  };
  struct Stick { // a line with round ends; r: half its width
    float ax, ay, bx, by, r;
    bool like(const Stick &o) const {
      return abs(ax - o.ax) < .1f && abs(ay - o.ay) < .1f && abs(bx - o.bx) < .1f && abs(by - o.by) < .1f && r == o.r;
    }
  };
  struct Box {
    double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
    void add(double a, double b, double c, double e) { x0 = min(x0, a), y0 = min(y0, b), x1 = max(x1, c), y1 = max(y1, e); }
    bool empty() const { return x1 <= x0 || y1 <= y0; }
  };
  // ---- leaving outlines -------------------------------------------------------
  bool open = false, on = false; // outlines are wanted this time; and of this element
  int ox = 0, oy = 0;            // where the speedometer is, whole pixels; all else is from there
  vector<Dab> dabs, sentDabs;
  vector<Stick> sticks, sentSticks;
  void element(double wanted) { on = open && wanted; }
  void dab(const vector<uint8_t> &cover, int made, int x, int y, int w, int h) {
    if (on && cover.size() == size_t(w) * h && w > 0)
      dabs.push_back({&cover, made, x - ox, y - oy, w, h});
  }
  void stick(double ax, double ay, double bx, double by, double wide) {
    if (on)
      sticks.push_back({float(ax - ox), float(ay - oy), float(bx - ox), float(by - oy), float(wide / 2)});
  }
  // ---- the picture (the thread's while Busy) ------------------------------------
  struct Job {
    vector<Dab> dabs;
    vector<uint8_t> pixels; // of all dabs, one after the other
    vector<Stick> sticks;
    Box box;
    double grow = 0, round = 0, blend = 0; // pixels, pixels, 0 to 1
    int x = 0, y = 0, w = 0, h = 0;        // the part of the screen it covers
    bool soft = false;
    double step = 1;                       // pixels per dot of the canvas
    int cols = 0, rows = 0;
  } job;
  vector<float> cover, far_, field, line, out, row;
  vector<int> at;
  vector<float> from;
  vector<uint8_t> rgba;
  // The lowest of parabolas standing at every dot (Felzenszwalb): squared distances along a row.
  void nearest(const float *f, float *to, int n) {
    int k = -1;
    for (int q = 0; q < n; q++) {
      if (f[q] >= 1e9f)
        continue;
      float s = -1e9f;
      while (k >= 0) {
        const int p = at[k];
        s = (f[q] - f[p] + float(q) * q - float(p) * p) / (2.f * (q - p));
        if (s > from[k])
          break;
        k--;
      }
      at[++k] = q, from[k] = k ? s : -1e9f;
    }
    if (k < 0) {
      fill(to, to + n, 1e9f);
      return;
    }
    const int last = k;
    for (int q = 0, i = 0; q < n; q++) {
      while (i < last && from[i + 1] < q)
        i++;
      const float d = float(q - at[i]);
      to[q] = d * d + f[at[i]];
    }
  }
  double took = 0; // seconds for the last picture
  void paint() {
    const auto start = chrono::steady_clock::now();
    draft();
    took = chrono::duration<double>(chrono::steady_clock::now() - start).count();
  }
  void draft() {
    const Job &j = job;
    rgba.assign(size_t(j.cols) * j.rows * 4, 255);
    const bool boxed = j.blend >= 1;
    // How far every dot is from the nearest element. A thin border needs all pixels; larger
    // it is smooth, and coarser dots do.
    const double k = j.soft ? j.step : max(j.step, sqrt(double(j.w) * j.h / (j.blend > 0 ? 60000 : 400000)));
    const int w = int(j.w / k) + 2, h = int(j.h / k) + 2;
    if (!boxed) {
      cover.assign(size_t(w) * h, 0);
      const uint8_t *p = j.pixels.data();
      const float part = float(1 / (255 * k * k));
      for (auto &n : j.dabs) {
        for (int y = 0; y < n.h; y++) {
          const int to = int((n.y + y - j.y) / k);
          for (int x = 0; x < n.w; x++, p++)
            if (*p)
              if (const int a = int((n.x + x - j.x) / k); a >= 0 && a < w && to >= 0 && to < h)
                cover[size_t(to) * w + a] += *p * part;
        }
      }
      const float f = float(k);
      for (auto &n : j.sticks) {
        const float ax = (n.ax - j.x) / f - .5f, ay = (n.ay - j.y) / f - .5f, dx = (n.bx - n.ax) / f, dy = (n.by - n.ay) / f, r = n.r / f,
                    all = max(1e-6f, dx * dx + dy * dy);
        for (int y = max(0, int(min(ay, ay + dy) - r - 1)); y <= min(h - 1, int(max(ay, ay + dy) + r + 2)); y++)
          for (int x = max(0, int(min(ax, ax + dx) - r - 1)); x <= min(w - 1, int(max(ax, ax + dx) + r + 2)); x++) {
            const float t = clamp(((x - ax) * dx + (y - ay) * dy) / all, 0.f, 1.f), u = x - ax - t * dx, v = y - ay - t * dy;
            float &c = cover[size_t(y) * w + x];
            c = max(c, min(1.f, r + .5f - sqrtf(u * u + v * v)));
          }
      }
      const int most = max(w, h);
      at.resize(most), from.resize(most), line.resize(most), out.resize(most), field.resize(cover.size());
      for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
          const float c = cover[size_t(y) * w + x], d = .5f - c;
          line[x] = c < .02f ? 1e9f : d > 0 ? d * d : 0;
        }
        nearest(line.data(), &field[size_t(y) * w], w);
      }
      for (int x = 0; x < w; x++) {
        for (int y = 0; y < h; y++)
          line[y] = field[size_t(y) * w + x];
        nearest(line.data(), out.data(), h);
        for (int y = 0; y < h; y++)
          field[size_t(y) * w + x] = sqrtf(out[y]) * f;
      }
    }
    if (j.soft)
      return shade(w, h, float(j.grow / k), float(1 / k));
    // Grown, and pulled towards the box around all of it.
    const float mx = float((j.box.x0 + j.box.x1) / 2 - j.x), my = float((j.box.y0 + j.box.y1) / 2 - j.y), r = float(j.round),
                hx = float((j.box.x1 - j.box.x0) / 2 + j.grow) - r, hy = float((j.box.y1 - j.box.y0) / 2 + j.grow) - r,
                blend = float(j.blend), grow = float(j.grow), sharp = float(1 / j.step);
    row.resize(w);
    for (int y = 0; y < j.rows; y++) {
      const float py = float((y + .5) * j.step), qy = abs(py - my) - hy;
      if (!boxed) {
        const float v = clamp(float(py / k - .5), 0.f, h - 1.001f);
        const int n = int(v);
        const float *a = &field[size_t(n) * w], *b = a + w, t = v - n;
        for (int x = 0; x < w; x++)
          row[x] = a[x] + (b[x] - a[x]) * t;
      }
      uint8_t *to = &rgba[size_t(y) * j.cols * 4 + 3];
      for (int x = 0; x < j.cols; x++, to += 4) {
        const float px = float((x + .5) * j.step);
        float d = 0;
        if (blend > 0) {
          const float qx = abs(px - mx) - hx;
          d = (qx > 0 && qy > 0 ? sqrtf(qx * qx + qy * qy) : max(qx, qy)) - r;
        }
        if (!boxed) {
          const float u = clamp(float(px / k - .5), 0.f, w - 1.001f);
          const int n = int(u);
          d = blend * d + (1 - blend) * (row[n] + (row[n + 1] - row[n]) * (u - n) - grow);
        }
        *to = uint8_t(clamp(.5f - d * sharp, 0.f, 1.f) * 255 + .5f);
      }
    }
  }
  // The soft kind: a tight shadow that hugs the elements, and a wide faint one that fades far
  // out. Each is the elements grown a part of the way, then blurred. Three times
  // the mean of its neighbors is as good as a real blur, and costs the same at any size.
  void shade(int w, int h, float grow, float unit) {
    auto blur = [&](float *p, int n, int stride, float wide) {
      const int whole = int(wide);
      const float part = wide - whole, all = 1 / (2 * wide + 1);
      auto get = [&](int i) { return i < 0 || i >= n ? 0.f : line[i]; };
      for (int i = 0; i < n; i++)
        line[i] = p[size_t(i) * stride];
      float sum = 0;
      for (int i = -whole; i <= whole; i++)
        sum += get(i);
      for (int i = 0; i < n; i++) {
        p[size_t(i) * stride] = max(0.f, (sum + part * (get(i - whole - 1) + get(i + whole + 1))) * all);
        sum += get(i + whole + 1) - get(i - whole);
      }
    };
    auto layer = [&](vector<float> &to, float grown, float wide) {
      to.resize(field.size());
      for (size_t i = 0; i < to.size(); i++)
        to[i] = clamp(.5f + grown - field[i] * unit, 0.f, 1.f);
      for (int n = 0; n < 3; n++) {
        for (int y = 0; y < h; y++)
          blur(&to[size_t(y) * w], w, 1, wide);
        for (int x = 0; x < w; x++)
          blur(&to[x], h, w, wide);
      }
    };
    layer(cover, .08f * grow, max(.4f, .065f * grow));
    layer(far_, .25f * grow, .25f * grow);
    for (int y = 0; y < job.rows; y++)
      for (int x = 0; x < job.cols; x++)
        rgba[(size_t(y) * job.cols + x) * 4 + 3] = uint8_t(min(1.f, 1 - (1 - .55f * cover[size_t(y) * w + x]) * (1 - .8f * far_[size_t(y) * w + x])) * 255 + .5f);
  }
  // ---- the thread --------------------------------------------------------------
  enum { Idle, Busy, Done };
  atomic<int> state{Idle};
  atomic<bool> quit{false};
  HANDLE thread = nullptr, go = nullptr;
  bool alone = false; // without the thread, for tests
  static DWORD WINAPI run(void *me) {
    auto &s = *static_cast<Backing *>(me);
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
  // ---- the overlay's side --------------------------------------------------------
  uint32_t id = 0;
  int madeW = 0, madeH = 0, made = 0; // the canvas; made: how many pictures so far
  int shownX = 0, shownY = 0;
  double shownStep = 1, wait = 1, sentGrow = -1;
  bool missing = false, blank = true, seen = false; // no canvas left; nothing to show; a box to glide from
  Box box, sentBox;
  chrono::steady_clock::time_point again{};
  void close(const vise_draw_api_v1 *d) {
    if (id)
      d->destroy_canvas(d->ctx, id);
    id = 0;
  }
  void off(const vise_draw_api_v1 *d) {
    close(d);
    missing = open = on = seen = false, blank = true, sentGrow = -1, wait = 1;
  }
  bool lost(const vise_draw_api_v1 *d) {
    close(d);
    missing = true, sentGrow = -1, again = chrono::steady_clock::now() + chrono::seconds(10);
    return false;
  }
  void take(const vise_draw_api_v1 *d) {
    if (state != Done)
      return;
    const Job &j = job;
    if (!id || j.cols != madeW || j.rows != madeH)
      close(d), id = d->create_canvas(d->ctx, j.cols, j.rows), madeW = j.cols, madeH = j.rows;
    // As in Label: which value means success is found out with a canvas that cannot exist.
    if (id && d->update_canvas(d->ctx, id, rgba.data(), rgba.size(), j.cols * 4) != d->update_canvas(d->ctx, UINT32_MAX, rgba.data(), rgba.size(), j.cols * 4))
      shownX = j.x, shownY = j.y, shownStep = j.step, missing = false, made++;
    else
      lost(d);
    state = Idle;
  }
  // Before the elements: shows the last picture, and asks for outlines if it is time for them.
  void draw(const vise_draw_api_v1 *d, double x, double y, Tint k, double alpha, double dt) {
    open = on = false;
    if (!canCanvas(d) || chrono::steady_clock::now() < again) {
      missing = true;
      return;
    }
    static const int none = d->draw_canvas(d->ctx, UINT32_MAX, 0, 0, 1, 1, 0, 0, 0, 0);
    ox = int(floor(x)), oy = int(floor(y));
    take(d);
    if (id && !blank &&
        d->draw_canvas(d->ctx, id, float(ox + shownX), float(oy + shownY), float(madeW * shownStep), float(madeH * shownStep), k.r, k.g, k.b, float(alpha)) == none)
      lost(d);
    wait += dt; // the thread rests four times as long as it works
    open = state == Idle && wait >= max(1 / 75., min(.05, 5 * took)) && chrono::steady_clock::now() >= again;
    dabs.clear(), sticks.clear();
  }
  // After them. grow: HUD units; z: pixels in one.
  bool sentSoft = false;
  void finish(const vise_draw_api_v1 *d, double grow, double z, bool soft = false) {
    if (!open)
      return;
    open = on = false;
    const double dt = min(wait, .1);
    wait = 0;
    Box all;
    for (auto &n : dabs)
      all.add(n.x, n.y, n.x + n.w, n.y + n.h);
    for (auto &n : sticks)
      all.add(min(n.ax, n.bx) - n.r, min(n.ay, n.by) - n.r, max(n.ax, n.bx) + n.r, max(n.ay, n.by) + n.r);
    blank = all.empty();
    if (blank) {
      seen = false, sentGrow = -1;
      return;
    }
    // The box glides when something appears or goes, instead of jumping.
    if (seen) {
      const double part = 1 - exp(-dt / .07);
      for (auto side : {&Box::x0, &Box::y0, &Box::x1, &Box::y1})
        box.*side += abs(all.*side - box.*side) < .3 ? all.*side - box.*side : (all.*side - box.*side) * part;
    } else
      box = all;
    seen = true;
    const double blend = soft ? 0 : [&] { const double t = sat((grow - Single) / (Boxed - Single)); return t * t * (3 - 2 * t); }();
    bool same = sentGrow == grow * z && sentSoft == soft;
    if (blend > 0)
      for (auto side : {&Box::x0, &Box::y0, &Box::x1, &Box::y1})
        same = same && abs(box.*side - sentBox.*side) < .05;
    if (blend < 1) {
      same = same && dabs == sentDabs && sticks.size() == sentSticks.size();
      for (size_t i = 0; same && i < sticks.size(); i++)
        same = sticks[i].like(sentSticks[i]);
    }
    if (same)
      return;
    Job &j = job;
    j.grow = grow * z, j.blend = blend, j.box = box, j.soft = sentSoft = soft;
    j.round = min({j.grow, Round * z, (box.x1 - box.x0) / 2 + j.grow, (box.y1 - box.y0) / 2 + j.grow});
    Box room = box;
    room.add(all.x0, all.y0, all.x1, all.y1);
    const double edge = j.grow * (soft ? 1.1 : 1) + (soft ? 6 : 2);
    j.x = int(floor(room.x0 - edge)), j.y = int(floor(room.y0 - edge));
    j.w = int(ceil(room.x1 + edge)) - j.x, j.h = int(ceil(room.y1 + edge)) - j.y;
    j.step = max(soft ? clamp(j.grow / 20, 1., 2.5) : 1., max(j.w, j.h) / 1024.); // what is soft needs fewer dots
    auto fit = [&](int need, int have) { // a canvas is kept while it is about right
      const int n = min(1024, (int(ceil(need / j.step)) + 63) / 64 * 64);
      return id && have >= n && have <= n + 128 ? have : n;
    };
    j.cols = fit(j.w, madeW), j.rows = fit(j.h, madeH);
    j.w = int(ceil(j.cols * j.step)), j.h = int(ceil(j.rows * j.step));
    j.dabs.clear(), j.pixels.clear(), j.sticks.clear();
    if (blend < 1) {
      j.dabs = dabs, j.sticks = sticks;
      for (auto &n : dabs)
        j.pixels.insert(j.pixels.end(), n.cover->begin(), n.cover->end());
    }
    sentDabs = dabs, sentSticks = sticks, sentBox = box, sentGrow = j.grow;
    if (!begin())
      lost(d);
    else if (alone)
      take(d);
  }
} backing;
