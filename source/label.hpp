// The MPH / KM/H label, rasterised at its exact pixel size.
// Included once by hud.cpp. The overlay's own text comes from cached glyphs that
// can be an eighth off in size and land between pixels, which looks soft at this
// size. Same typeface (Segoe UI), so the layout does not move.
#pragma once
struct Label {
  uint32_t id = 0;
  int w = 0, h = 0;
  string text;
  double px = 0, gap = 0, cell = 0; // what the texture holds
  double wantPx = 0, wantGap = 0;
  chrono::steady_clock::time_point changed{};
  bool broken = false;
  vector<uint8_t> cover; // how solid each pixel is, for the background
  int made = 0;
  static constexpr int pad = 2;

  static bool supported(const vise_draw_api_v1 *d) {
    return d->size >= offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void *) &&
           d->create_canvas && d->update_canvas && d->draw_canvas &&
           d->destroy_canvas;
  }
  // Letter height (GDI cell) whose advances add up to what the host measured, so
  // the letters keep the size the host would draw whatever its size convention.
  static double fit(const string &s, double advance, double size) {
    double natural = 0;
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(1000, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                             OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             DEFAULT_PITCH, L"Segoe UI");
    if (dc && font) {
      auto old = SelectObject(dc, font);
      for (char c : s) {
        SIZE z{};
        GetTextExtentPoint32A(dc, &c, 1, &z);
        natural += z.cx / 1000.;
      }
      SelectObject(dc, old);
    }
    if (font)
      DeleteObject(font);
    if (dc)
      DeleteDC(dc);
    double cell = natural > 0 ? advance / natural : size;
    return cell > size * .7 && cell < size * 1.6 ? cell : size;
  }
  // Text drawn several times larger with GDI, then averaged down to coverage.
  static bool raster(const wstring &s, const vector<double> &at, double px, int w,
                     int h, vector<uint8_t> &out) {
    const int ss = px > 128 ? 4 : 8;
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), w * ss, -h * ss, 1, 32, BI_RGB};
    void *bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    HFONT font = CreateFontW(int(lround(px * ss)), 0, 0, 0, FW_NORMAL, 0, 0, 0,
                             DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    bool ok = bmp && font && bits;
    if (ok) {
      auto oldBmp = SelectObject(dc, bmp);
      auto oldFont = SelectObject(dc, font);
      SetBkMode(dc, TRANSPARENT);
      SetTextColor(dc, RGB(255, 255, 255));
      for (size_t i = 0; i < s.size(); i++)
        ok = TextOutW(dc, int(lround((at[i] + pad) * ss)), pad * ss, &s[i], 1) && ok;
      GdiFlush();
      auto src = static_cast<const uint8_t *>(bits);
      out.assign(size_t(w) * h * 4, 255);
      for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
          int sum = 0;
          for (int j = 0; j < ss; j++) {
            auto p = src + (size_t(y * ss + j) * w * ss + x * ss) * 4 + 1;
            for (int i = 0; i < ss; i++)
              sum += p[i * 4];
          }
          out[(size_t(y) * w + x) * 4 + 3] = uint8_t(sum / (ss * ss));
        }
      SelectObject(dc, oldFont);
      SelectObject(dc, oldBmp);
    }
    if (font)
      DeleteObject(font);
    if (bmp)
      DeleteObject(bmp);
    if (dc)
      DeleteDC(dc);
    return ok;
  }
  // x, y: top left of the text in pixels. at: pen position of each letter.
  // False means the caller should draw ordinary text.
  bool draw(const vise_draw_api_v1 *d, const string &s, const vector<double> &at,
            double total, double size, double spacing, double x, double y, Tint k,
            double alpha, bool shadow, double shift) {
    if (broken || !supported(d) || size < 4)
      return false;
    auto now = chrono::steady_clock::now();
    if (size != wantPx || spacing != wantGap) {
      wantPx = size;
      wantGap = spacing;
      changed = now;
    }
    bool stale = !id || s != text || size != px || spacing != gap;
    // While a size slider moves, stretch the old texture instead of rebuilding.
    if (stale && (!id || s != text || now - changed > chrono::milliseconds(150))) {
      double tall = fit(s, total - spacing * double(s.size()), size);
      int nw = int(ceil(total)) + 2 * pad, nh = int(ceil(tall)) + 2 * pad;
      vector<uint8_t> pixels;
      if (nw > 1024 || nh > 1024 || !raster(wstring(s.begin(), s.end()), at, tall, nw, nh, pixels))
        return false;
      if (id)
        d->destroy_canvas(d->ctx, id);
      id = d->create_canvas(d->ctx, nw, nh);
      // The header does not say which value means success, so compare with what
      // a canvas that cannot exist returns.
      if (!id || d->update_canvas(d->ctx, id, pixels.data(), pixels.size(), nw * 4) ==
                     d->update_canvas(d->ctx, UINT32_MAX, pixels.data(), pixels.size(), nw * 4)) {
        broken = true;
        return false;
      }
      w = nw;
      h = nh;
      made++;
      cover.resize(size_t(w) * h);
      for (size_t i = 0; i < cover.size(); i++)
        cover[i] = pixels[i * 4 + 3];
      text = s;
      px = size;
      cell = tall;
      gap = spacing;
    }
    double z = size / px;
    float X = float(round(x - pad * z)), 
          // Segoe UI's baseline sits .81 of the way down; keep it where it was.
          Y = float(round(y - (cell - px) * .81 * z - pad * z)),
          W = float(w * z), H = float(h * z);
    static const int missing = d->draw_canvas(d->ctx, UINT32_MAX, X, Y, W, H, 0, 0, 0, 0);
    backing.dab(cover, made, int(X), int(Y), w, h);
    if (shadow) {
      float o = float(max(1., round(shift)));
      d->draw_canvas(d->ctx, id, X + o, Y + o, W, H, 0, 0, 0, float(alpha * .45));
    }
    return d->draw_canvas(d->ctx, id, X, Y, W, H, k.r, k.g, k.b, float(alpha)) != missing;
  }
} unitLabel;
bool canCanvas(const vise_draw_api_v1 *d) { return Label::supported(d); }
// The outlines of letters that the overlay draws itself, for the background.
struct Outlines {
  struct Letter {
    vector<uint8_t> cover;
    int w = 0, h = 0, made = 0;
  };
  map<pair<int, wchar_t>, Letter> letters;
  int count = 0;
  // cell: letter height as in Label::fit, pixels. x, y: top left of the text; at: the pen there.
  void leave(const wstring &s, const vector<double> &at, double size, double cell, double x, double y) {
    if (letters.size() > 300)
      letters.clear();
    const int px = int(lround(cell * 4)); // in quarters
    for (size_t i = 0; i < s.size(); i++) {
      if (s[i] == L' ')
        continue;
      auto &n = letters[{px, s[i]}];
      if (!n.made) {
        n.w = int(ceil(cell * 1.3)) + 2 * Label::pad, n.h = int(ceil(cell)) + 2 * Label::pad, n.made = ++count;
        if (vector<uint8_t> p; Label::raster(wstring(1, s[i]), {0}, px / 4., n.w, n.h, p))
          for (size_t k = 3; k < p.size(); k += 4)
            n.cover.push_back(p[k]);
      }
      backing.dab(n.cover, n.made, int(lround(x + at[i])) - Label::pad, int(lround(y - (cell - size) * .81)) - Label::pad, n.w, n.h);
    }
  }
} outlines;
