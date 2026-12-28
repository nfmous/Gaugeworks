// Pictures for the overlay. It has only 16 canvases at once for all mods together, so a
// picture that gets none is drawn as rectangles instead and looks the same. Included once
// by hud.cpp.
#pragma once
struct Piece { // on whole pixels
  int x, y, w, h;
  float r, g, b, a;
  bool like(const Piece &o) const { // nobody can see such a difference
    constexpr float Same = 3.5f / 255;
    return abs(a - o.a) < Same && (max(a, o.a) < Same || abs(r - o.r) < Same && abs(g - o.g) < Same && abs(b - o.b) < Same);
  }
};
// Mixes layers, the lowest first. Colors are times opacity in here.
struct Mix {
  struct Cell { float r, g, b, a; };
  int w = 0, h = 0;
  vector<Cell> cells;
  void clear(int W, int H) { w = W, h = H, cells.assign(size_t(W) * H, Cell{}); }
  void add(int x, int y, const Tint &k, float a) {
    Cell &p = cells[size_t(y) * w + x];
    const float rest = 1 - a;
    p = {k.r * a + p.r * rest, k.g * a + p.g * rest, k.b * a + p.b * rest, a + p.a * rest};
  }
  Piece at(int x, int y) const {
    const Cell &p = cells[size_t(y) * w + x];
    return p.a > 0 ? Piece{x, y, 1, 1, p.r / p.a, p.g / p.a, p.b / p.a, p.a} : Piece{x, y, 1, 1};
  }
  vector<Piece> pieces() const {
    vector<Piece> out;
    vector<size_t> above, row; // pieces that reach down to the last row, from the left
    for (int y = 0; y < h; y++) {
      row.clear();
      size_t next = 0;
      for (int x = 0; x < w;) {
        if (cells[size_t(y) * w + x].a <= 0) {
          x++;
          continue;
        }
        Piece n = at(x, y);
        while (x + n.w < w && at(x + n.w, y).like(n))
          n.w++;
        if (n.a >= 1.f / 255) {
          while (next < above.size() && out[above[next]].x < x)
            next++;
          if (next < above.size() && out[above[next]].x == x && out[above[next]].w == n.w && out[above[next]].like(n))
            out[above[next]].h++, row.push_back(above[next]);
          else
            row.push_back(out.size()), out.push_back(n);
        }
        x += n.w;
      }
      above.swap(row);
    }
    return out;
  }
  const vector<uint8_t> &bytes() const {
    static vector<uint8_t> out; // kept, as fresh memory is slow
    out.assign(cells.size() * 4, 0);
    for (size_t i = 0; i < cells.size(); i++)
      if (const Cell &p = cells[i]; p.a > 0) {
        const float up = 255 / p.a;
        uint8_t *to = &out[i * 4];
        to[0] = uint8_t(min(255.f, p.r * up + .5f)), to[1] = uint8_t(min(255.f, p.g * up + .5f));
        to[2] = uint8_t(min(255.f, p.b * up + .5f)), to[3] = uint8_t(min(255.f, p.a * 255 + .5f));
      }
    return out;
  }
  static int room(int n) { return (n + 31) / 32 * 32; } // so a canvas fits a while
};
// One canvas that is kept, and filled again when the picture changes.
struct Slate {
  uint32_t id = 0;
  int w = 0, h = 0;
  chrono::steady_clock::time_point again{}; // not before then, after there was none
  bool ready(const vise_draw_api_v1 *d) const { return Label::supported(d) && chrono::steady_clock::now() >= again; }
  bool fill(const vise_draw_api_v1 *d, const Mix &m) {
    if (!id || m.w != w || m.h != h) {
      if (id)
        d->destroy_canvas(d->ctx, id);
      id = d->create_canvas(d->ctx, m.w, m.h), w = m.w, h = m.h;
    }
    const auto &rgba = m.bytes();
    // As in Label: which value means success is found out with a canvas that cannot exist.
    return id && d->update_canvas(d->ctx, id, rgba.data(), rgba.size(), w * 4) != d->update_canvas(d->ctx, UINT32_MAX, rgba.data(), rgba.size(), w * 4) || lost(d);
  }
  bool draw(const vise_draw_api_v1 *d, int x, int y, double alpha) {
    static const int missing = d->draw_canvas(d->ctx, UINT32_MAX, 0, 0, 1, 1, 0, 0, 0, 0);
    return d->draw_canvas(d->ctx, id, float(x), float(y), float(w), float(h), 1, 1, 1, float(alpha)) != missing || lost(d);
  }
  void close(const vise_draw_api_v1 *d) {
    if (id)
      d->destroy_canvas(d->ctx, id);
    id = 0;
  }
  bool lost(const vise_draw_api_v1 *d) {
    close(d);
    again = chrono::steady_clock::now() + chrono::seconds(10);
    return false;
  }
};
inline void drawPieces(const vise_draw_api_v1 *d, const vector<Piece> &all, int x, int y, double alpha) {
  for (auto &n : all)
    d->draw_rect(d->ctx, float(x + n.x), float(y + n.y), float(n.w), float(n.h), n.r, n.g, n.b, float(alpha * n.a), 0);
}
// Letters of a frame that belong together, as one picture.
struct Words {
  struct Blot { // one letter or one layer of it, in one color
    const vector<uint8_t> *cover;
    int made, x, y, w, h; // made: tells pictures apart
    Tint ink;
    float much;
    bool same(const Blot &o, int dx, int dy) const {
      return made == o.made && x - dx == o.x && y - dy == o.y && abs(much - o.much) < .01f && abs(ink.r - o.ink.r) < .02f && abs(ink.g - o.ink.g) < .02f && abs(ink.b - o.ink.b) < .02f;
    }
  };
  vector<Blot> now, shown; // to draw; in the picture, from its corner
  Slate slate;
  Mix mix;
  vector<Piece> pieces;
  bool cut = false, filled = false; // pieces and slate are of what is shown
  uint64_t idle = 0;
  void draw(const vise_draw_api_v1 *d, double alpha) {
    if (now.empty()) {
      if (++idle == 300) // another font is used: leave the canvas to others
        slate.close(d), filled = false;
      return;
    }
    idle = 0;
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -x0, y1 = -y0;
    for (auto &b : now)
      x0 = min(x0, b.x), y0 = min(y0, b.y), x1 = max(x1, b.x + b.w), y1 = max(y1, b.y + b.h);
    bool same = now.size() == shown.size();
    for (size_t i = 0; same && i < now.size(); i++)
      same = now[i].same(shown[i], x0, y0);
    if (!same) {
      mix.clear(Mix::room(x1 - x0), Mix::room(y1 - y0));
      for (auto &b : now) {
        b.x -= x0, b.y -= y0;
        for (int j = 0, i = 0; j < b.h; j++)
          for (int k = 0; k < b.w; k++, i++)
            if ((*b.cover)[i])
              mix.add(b.x + k, b.y + j, b.ink, (*b.cover)[i] / 255.f * b.much);
      }
      shown.swap(now), cut = filled = false;
    }
    now.clear();
    if (slate.ready(d) && mix.w <= 2048 && mix.h <= 2048) {
      if (!filled || !slate.id)
        filled = slate.fill(d, mix);
      if (filled && slate.draw(d, x0, y0, alpha))
        return;
      filled = false;
    }
    if (!cut)
      pieces = mix.pieces(), cut = true;
    drawPieces(d, pieces, x0, y0, alpha);
  }
};
