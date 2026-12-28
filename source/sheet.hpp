// Drawing beneath the game's own interface. The host's overlay is painted over the
// finished picture; the game's script sprites can go under its pop-ups. Letters and
// line pieces are drawn once onto pages, and every frame becomes a list of pieces of
// them. Gaugeworks.luau reads pages and frames from Board (read-only), hands them
// to the game and answers with what it has. Until it has everything, and whenever it
// stops answering, the overlay draws instead.
// Included once by hud.cpp, after fonts.hpp and before curve.hpp.
#pragma once
struct Sprite {
  float x, y, w, h, u1, v1, u2, v2; // middle and size, fractions of the screen; part of the page
  uint32_t rgba, page;
};
struct Board { // the script knows this layout
  static constexpr int Frames = 4, Pages = 16, Most = 380; // the game shows 400, for all mods
  char magic[8] = {'S', 'P', 'D', 'U', 'N', 'D', 'R', '1'};
  atomic<uint32_t> latest{0};
  uint32_t reserved = 0;
  struct Page {
    uint32_t id, w, h, bytes;
    uint64_t at;
  } pages[Pages] = {};
  struct Frame {
    atomic<uint32_t> seq{0};
    uint32_t count = 0;
    Sprite list[Most];
  } frames[Frames];
} board;
static_assert(sizeof(Sprite) == 40 && offsetof(Board, pages) == 16 && offsetof(Board, frames) == 400 &&
              sizeof(Board::Frame) == 8 + 380 * 40);
struct Sheet {
  static constexpr int Wide = 1024, Tall = 1024;
  struct Cell {
    int w = 0, h = 0, x = 0, y = 0;
    uint32_t page = 0;
  };
  struct Page {
    int h = 0, slot = -1, live = 0;
    vector<uint8_t> rgba;
  };
  map<uint32_t, Cell> cells;
  map<uint32_t, Page> pages;
  struct Stamp {
    uint32_t id = 0;
    uint64_t used = 0;
  };
  map<string, Stamp> stamps; // drawings of our own, by what they show
  uint32_t nextCell = 1, nextPage = 1, open = 0;
  int penX = 0, penY = 0, row = 0;
  vector<Sprite> list;
  vector<int> layers;
  int layer = 0;
  double W = 1, H = 1;
  bool dry = false, missing = false, full = false, touched = false;
  uint32_t seq = 0, since = 0; // since: the first frame of this unbroken run
  uint64_t frame = 0;
  // From the script: the last frame it drew and the pages the game has.
  uint32_t drawn = 0;
  vector<uint32_t> ready;
  chrono::steady_clock::time_point answered{};

  bool place(Cell &c) {
    if (c.w + 2 > Wide || c.h + 2 > Tall)
      return false;
    if (open && penX + c.w + 2 > Wide)
      penX = 0, penY += row, row = 0;
    if (open && penY + c.h + 2 > Tall)
      seal();
    if (!open) {
      open = nextPage++;
      auto &p = pages[open];
      p.rgba.assign(size_t(Wide) * Tall * 4, 0);
      penX = penY = row = 0;
    }
    c.page = open, c.x = penX + 1, c.y = penY + 1;
    penX += c.w + 2, row = max(row, c.h + 2);
    pages[open].live++;
    return true;
  }
  void seal() { // no more changes: the game can have it
    if (!open)
      return;
    auto &p = pages[open];
    p.h = 64;
    while (p.h < penY + row)
      p.h *= 2;
    // Clear pixels are white too, or edges would darken where the game blends them.
    for (size_t i = 0; i < size_t(Wide) * p.h; i++)
      if (!p.rgba[i * 4 + 3])
        p.rgba[i * 4] = p.rgba[i * 4 + 1] = p.rgba[i * 4 + 2] = 255;
    p.rgba.resize(size_t(Wide) * p.h * 4);
    p.rgba.shrink_to_fit();
    for (int i = 0; i < Board::Pages && p.slot < 0; i++)
      if (!board.pages[i].id) {
        p.slot = i;
        board.pages[i] = {0, uint32_t(Wide), uint32_t(p.h), uint32_t(p.rgba.size()), uint64_t(p.rgba.data())};
        atomic_thread_fence(memory_order_release);
        board.pages[i].id = open;
      }
    open = 0;
  }
  void drop(uint32_t id) {
    auto c = cells.find(id);
    if (c == cells.end())
      return;
    auto p = pages.find(c->second.page);
    if (p != pages.end() && !--p->second.live && p->first != open)
      forget(p);
    cells.erase(c);
  }
  map<uint32_t, Page>::iterator forget(map<uint32_t, Page>::iterator p) {
    if (p->second.slot >= 0)
      board.pages[p->second.slot] = {};
    return pages.erase(p);
  }
  void reset() {
    for (auto p = pages.begin(); p != pages.end();)
      p = forget(p);
    cells.clear();
    stamps.clear();
    open = 0;
  }
  bool crowded() const { return pages.size() > 8; }
  // Part of a cell (all of it by default) at whole or broken pixels.
  bool put(uint32_t id, double x, double y, double w, double h, Tint k, double a, double cx = 0, double cy = 0,
           double cw = -1, double ch = -1) {
    auto c = cells.find(id);
    if (c == cells.end())
      return false;
    if (dry || a <= 0)
      return true;
    if (list.size() >= Board::Most) {
      full = true;
      return true;
    }
    auto &q = c->second;
    if (cw < 0)
      cw = q.w, ch = q.h;
    auto &p = pages[q.page];
    if (q.page == open || find(ready.begin(), ready.end(), q.page) == ready.end())
      missing = true;
    const double tall = q.page == open ? Tall : p.h;
    auto byte = [](double v) { return uint32_t(lround(255 * clamp(v, 0., 1.))); };
    list.push_back({float((x + w / 2) / W), float((y + h / 2) / H), float(w / W), float(h / H),
                    float((q.x + cx) / Wide), float((q.y + cy) / tall), float((q.x + cx + cw) / Wide),
                    float((q.y + cy + ch) / tall), byte(k.r) | byte(k.g) << 8 | byte(k.b) << 16 | byte(a) << 24, q.page});
    layers.push_back(layer++);
    return true;
  }
  // Letters drawn one by one: all their shadows and glows go behind all their ink.
  size_t startText() const { return list.size(); }
  void endText(size_t from) {
    vector<size_t> order;
    for (size_t i = from; i < list.size(); i++)
      order.push_back(i);
    stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return layers[a] < layers[b]; });
    vector<Sprite> sorted;
    for (size_t i : order)
      sorted.push_back(list[i]);
    copy(sorted.begin(), sorted.end(), list.begin() + from);
  }
  template <class F> uint32_t stamp(const string &key, int w, int h, F fill) {
    auto &s = stamps[key];
    s.used = frame;
    if (!s.id) {
      vector<uint8_t> p(size_t(w) * h * 4, 255);
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
          p[(size_t(y) * w + x) * 4 + 3] = uint8_t(lround(255 * clamp(fill(x, y), 0., 1.)));
      Cell c{w, h};
      if (!place(c))
        return 0;
      s.id = nextCell++;
      cells[s.id] = c;
      write(c, p.data(), w * 4);
    }
    return s.id;
  }
  void write(const Cell &c, const uint8_t *p, uint32_t stride) {
    auto &to = pages[c.page].rgba;
    for (int y = 0; y < c.h; y++)
      memcpy(&to[(size_t(c.y + y) * Wide + c.x) * 4], p + size_t(y) * stride, size_t(c.w) * 4);
  }
  // Strokes with square ends, in pixels: how much of a pixel they cover.
  struct Stroke {
    double x1, y1, x2, y2;
  };
  static double covered(const vector<Stroke> &strokes, double width, double x, double y) {
    double most = 0;
    for (auto &s : strokes) {
      double dx = s.x2 - s.x1, dy = s.y2 - s.y1, n = max(1e-6, hypot(dx, dy)), along = ((x - s.x1) * dx + (y - s.y1) * dy) / n,
             off = abs((x - s.x1) * dy - (y - s.y1) * dx) / n;
      auto unit = [](double v) { return clamp(v, 0., 1.); };
      most = max(most, unit(width / 2 + .5 - off) * unit(along + .5) * unit(n - along + .5));
    }
    return most;
  }
  // The RPM line in pieces 8 pixels wide, one per slope from -1.25 to 1.25. Pieces end
  // on whole pixel columns, so they meet without gaps or overlaps.
  static constexpr int Slopes = 81, Step = 10;
  static constexpr double PerSlope = 32;
  static int rodHeight(double t) { return (int(ceil(t * 1.601 + 12)) + 4) / 2 * 2; }
  uint32_t rod(double t) {
    char key[40];
    snprintf(key, sizeof key, "rod %.3f", t);
    const int h = rodHeight(t);
    return stamp(key, Slopes * Step, h, [&](int x, int y) {
      const double s = (x / Step - Slopes / 2) / PerSlope, half = t / 2 * sqrt(1 + s * s);
      double sum = 0;
      for (int i = 0; i < 4; i++) {
        double middle = h / 2. - s * (x % Step - 1 + (i + .5) / 4 - 4);
        sum += max(0., min(middle + half, y + 1.) - max(middle - half, double(y))) / 4;
      }
      return sum;
    });
  }
  // The host's drawing calls, with canvases kept here.
  const vise_draw_api_v1 *calls(const vise_draw_api_v1 *real);
  void begin(double w, double h) {
    W = w, H = h;
    list.clear();
    layers.clear();
    layer = 0;
    missing = full = dry = false;
    ++frame;
    if (frame % 120 == 0)
      for (auto i = stamps.begin(); i != stamps.end();)
        if (i->second.used + 1800 < frame) {
          drop(i->second.id);
          i = stamps.erase(i);
        } else
          ++i;
  }
  void publish(bool any) {
    auto &f = board.frames[++seq % Board::Frames];
    f.seq = 0;
    f.count = any ? uint32_t(list.size()) : 0;
    if (any)
      copy(list.begin(), list.end(), f.list);
    f.seq = seq;
    board.latest = seq;
    touched = true;
  }
  bool alive() const { return drawn && chrono::steady_clock::now() - answered < chrono::milliseconds(250); }
  // True once the game shows this run of frames, so the overlay can rest.
  bool end() {
    seal();
    const bool whole = !missing && !full;
    publish(whole);
    if (!whole || !alive())
      since = 0;
    else if (!since)
      since = seq;
    return since && drawn >= since;
  }
  void clear() { // nothing beneath
    since = 0;
    auto &f = board.frames[seq % Board::Frames];
    if (seq && f.count)
      publish(false);
  }
} sheet;
const vise_draw_api_v1 *Sheet::calls(const vise_draw_api_v1 *real) {
  static vise_draw_api_v1 d;
  d = {};
  memcpy(&d, real, min<size_t>(sizeof d, real->size));
  d.size = max<uint32_t>(real->size, offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void *));
  d.create_canvas = [](void *, uint32_t w, uint32_t h) {
    Cell c{int(w), int(h)};
    if (!sheet.place(c))
      return 0u;
    sheet.cells[sheet.nextCell] = c;
    return sheet.nextCell++;
  };
  d.update_canvas = [](void *, uint32_t id, const uint8_t *p, size_t, uint32_t stride) {
    auto c = sheet.cells.find(id);
    if (c == sheet.cells.end())
      return 0;
    sheet.write(c->second, p, stride);
    return 1;
  };
  d.draw_canvas = [](void *, uint32_t id, float x, float y, float w, float h, float r, float g, float b, float a) {
    Tint k(0);
    k.r = r, k.g = g, k.b = b;
    return int32_t(sheet.put(id, x, y, w, h, k, a));
  };
  d.destroy_canvas = [](void *, uint32_t id) { sheet.drop(id); };
  return &d;
}
// "frame page page ...": the frame the game was just given and the pages it has.
void receiveUnder(void *, vise_str_view_t, vise_str_view_t payload) {
  if (!payload.data || !payload.len || payload.len > 200)
    return;
  string text(payload.data, payload.len);
  vector<uint32_t> n;
  for (const char *p = text.data(), *end = p + text.size(); p < end;) {
    uint32_t v = 0;
    auto r = from_chars(p, end, v);
    if (r.ec == errc())
      n.push_back(v), p = r.ptr;
    else
      ++p;
  }
  if (n.empty())
    return;
  lock_guard<mutex> lock(gate);
  sheet.drawn = n[0];
  sheet.ready.assign(n.begin() + 1, n.end());
  sheet.answered = chrono::steady_clock::now();
}
