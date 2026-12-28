// The stylized fonts: every piece of HUD text in one of ten looks.
// Included once by hud.cpp, after label.hpp. Index 0 is the original look and does
// not come through here. Text is rasterised at its exact pixel size and kept while in use;
// a glow or an outline is a second picture behind it. In the overlay, letters that belong
// together become one canvas (Words); on the sheet each has a place of its own.
#pragma once
enum Back { Plain, Neon, Outline, Ghost };
struct Face {
  const char *name;
  const wchar_t *family; // comes with Windows; null for the drawn LED segments
  int weight;
  double lean, stretch, size, track; // slant, width, height, letter gap in heights
  Back back;
};
constexpr Face faces[] = {
    {"Original", L"Segoe UI", 400, 0, 1, 1, 0, Plain},
    {"Vice Script", L"Segoe Script", 700, .1, .92, 1.06, -.02, Neon},
    {"Neon Tube", L"Bahnschrift Light", 400, 0, 1.06, 1, .07, Neon},
    {"Comic Book", L"Comic Sans MS", 700, .06, 1, 1.02, .02, Outline},
    {"Executive", L"Segoe UI Semibold", 600, 0, 1, 1, 0, Plain},
    {"Autobahn", L"Bahnschrift SemiBold SemiConden", 600, 0, 1, 1, .03, Plain},
    {"Supercar", L"Segoe UI Black", 900, .24, 1.12, .95, .02, Plain},
    {"Digital Dash", nullptr, 0, .1, 1, 1, .16, Ghost},
    {"Muscle", L"Impact", 400, .16, 1.08, 1.04, .05, Outline},
    {"Grand Tourer", L"Palatino Linotype", 700, .14, 1, 1, .02, Plain},
};
constexpr int faceCount = int(size(faces));

// Fourteen segments: a top, b c right, d bottom, e f left, g h middle halves,
// i j k the upper diagonal, post and diagonal, l m n the lower ones, . a dot.
const char *segments(wchar_t c) {
  static const char *digit[] = {"abcdef", "bc", "abdegh", "abcdgh", "bcfgh",
                                "acdfgh", "acdefgh", "abc", "abcdefgh", "abcdfgh"};
  static const char *letter[] = {
      "abcefgh", "abcdhjm", "adef", "abcdjm", "adefgh", "aefg", "acdefh", "bcefgh", "adjm",
      "bcde", "efgkn", "def", "bcefik", "bcefin", "abcdef", "abefgh", "abcdefn", "abefghn",
      "acdfgh", "ajm", "bcdef", "efkl", "bcefln", "ikln", "ikm", "adkl"};
  if (c >= '0' && c <= '9')
    return digit[c - '0'];
  if (c >= 'a' && c <= 'z')
    c -= 32;
  if (c >= 'A' && c <= 'Z')
    return letter[c - 'A'];
  switch (c) {
  case ' ': return "";
  case '-': case '~': case 0x2013: return "gh";
  case '/': return "kl";
  case '\'': case 0x2019: return "j";
  case '.': case ',': return ".";
  case '&': return "acdefgin";
  case '+': return "ghjm";
  case '(': return "kn";
  case ')': return "il";
  }
  return nullptr;
}
wstring widen(const string &s) {
  wstring w(s.size(), 0);
  w.resize(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size())));
  return w;
}
// The LED face knows few letters: accents are dropped, and other scripts get Autobahn.
int faceFor(int face, wstring &w) {
  if (faces[face].family)
    return face;
  wstring plain;
  for (wchar_t c : w) {
    if (segments(c)) {
      plain += c;
      continue;
    }
    wchar_t parts[8];
    int n = FoldStringW(MAP_COMPOSITE, &c, 1, parts, 8);
    if (n < 2 || !segments(parts[0]))
      return 5;
    plain += parts[0];
  }
  w = plain;
  return face;
}

// Chinese letters come from one font, whatever the look: it has the weight, the slant and the glow
// of the look. Null when Windows has none (language.hpp).
const wchar_t *hanFamily();
bool isHan(wchar_t c) { return c >= 0x2E80; }
bool anyHan(const wstring &w) { return any_of(w.begin(), w.end(), isHan); }

struct Type {
  static constexpr double HanSize = 1.28; // in cap heights, so they stand a little over capitals
  // Sizes are cap heights, so every look fills the same space.
  static constexpr double em = 512, ledWidth = .56;
  struct Metrics {
    double cap = 0;
    map<wchar_t, double> advance;
  };
  Metrics metrics[faceCount];
  struct Item {
    uint32_t ink = 0, back = 0; // on the sheet
    vector<uint8_t> inkCover, backCover; // in the overlay
    int made = 0;
    int w = 0, h = 0, left = 0, top = 0; // left, top: from the pen and the baseline
    uint64_t used = 0;
    bool failed = false;
  };
  map<string, Item> items;
  uint64_t frame = 0;
  bool sheet = false;
  enum Group { Speed, Rpm, Other, Menu, Groups };
  Words words[Groups];
  int group = Other, count = 0;
  double full = 1; // the opacity words are drawn with, so a fade changes no picture
  void begin(int g) { group = g; }
  void show(const vise_draw_api_v1 *d, int g) { words[g].draw(d, full); }
  size_t most = 96; // more than this, and whatever is not on screen goes at once

  static HFONT open(const Face &f, double cell) {
    return CreateFontW(-int(lround(cell)), 0, 0, 0, f.weight, 0, 0, 0, DEFAULT_CHARSET,
                       OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                       DEFAULT_PITCH, f.family);
  }
  // Pen step after a letter, for a cap height of 1.
  double step(int i, wchar_t c) {
    const Face &f = faces[i];
    if (isHan(c) && hanFamily()) // all are square
      return HanSize * f.size * f.stretch + f.track;
    if (!f.family)
      return (c == '.' || c == ',' ? 0 : c == ' ' ? .4 : ledWidth) + f.track + (c == '.' ? .1 : 0);
    auto &m = metrics[i];
    auto found = m.advance.find(c);
    if (found == m.advance.end()) {
      double units = em / 2;
      HDC dc = CreateCompatibleDC(nullptr);
      HFONT font = open(f, em);
      if (dc && font) {
        auto old = SelectObject(dc, font);
        if (!m.cap) {
          GLYPHMETRICS g{};
          MAT2 one{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
          m.cap = GetGlyphOutlineW(dc, 'H', GGO_METRICS, &g, 0, nullptr, &one) == GDI_ERROR ||
                          !g.gmBlackBoxY
                      ? em * .7
                      : g.gmBlackBoxY;
        }
        SIZE z{};
        if (GetTextExtentPoint32W(dc, &c, 1, &z))
          units = z.cx;
        SelectObject(dc, old);
      }
      if (font)
        DeleteObject(font);
      if (dc)
        DeleteDC(dc);
      found = m.advance.emplace(c, units).first;
    }
    return found->second / (m.cap ? m.cap : em * .7) * f.stretch * f.size + f.track;
  }
  double width(int face, const wstring &w, double cap, double gap = 0) {
    face = clamp(face, 0, faceCount - 1);
    double sum = 0;
    for (wchar_t c : w)
      sum += step(face, c) * cap + gap;
    return w.empty() ? 0 : sum - gap - faces[face].track * cap;
  }
  static void blur(vector<float> &a, int w, int h, int r) {
    vector<float> b(a.size());
    for (int pass = 0; pass < 2; pass++) {
      for (int y = 0; y < h; y++) {
        float sum = 0;
        for (int x = -r; x < w; x++) {
          if (x + r < w) sum += a[size_t(y) * w + x + r];
          if (x - r - 1 >= 0) sum -= a[size_t(y) * w + x - r - 1];
          if (x >= 0) b[size_t(y) * w + x] = sum / (2 * r + 1);
        }
      }
      for (int x = 0; x < w; x++) {
        float sum = 0;
        for (int y = -r; y < h; y++) {
          if (y + r < h) sum += b[size_t(y + r) * w + x];
          if (y - r - 1 >= 0) sum -= b[size_t(y - r - 1) * w + x];
          if (y >= 0) a[size_t(y) * w + x] = sum / (2 * r + 1);
        }
      }
    }
  }
  static void ledStroke(HDC dc, const char *on, double x, double base, double cap, bool fine) {
    // Flat bars with pointed ends, a hair apart, as on an eighties cluster.
    // Small text gets heavier bars without gaps, or it would fall apart.
    const double t = cap * (fine ? .17 : .125), W = cap * ledWidth, h = cap / 2, g = t * (fine ? -.2 : .12);
    const bool whole = strchr(on, 'g') && strchr(on, 'h') && !strpbrk(on, "ijklmn");
    auto shape = [&](initializer_list<pair<double, double>> p) {
      POINT q[8];
      int n = 0;
      for (auto &[a, b] : p)
        q[n++] = {LONG(lround(x + a)), LONG(lround(base - cap + b))};
      Polygon(dc, q, n);
    };
    auto across = [&](double a, double b, double y) {
      shape({{a + g, y}, {a + g + t / 2, y - t / 2}, {b - g - t / 2, y - t / 2},
             {b - g, y}, {b - g - t / 2, y + t / 2}, {a + g + t / 2, y + t / 2}});
    };
    auto down = [&](double X, double a, double b) {
      shape({{X, a + g}, {X + t / 2, a + g + t / 2}, {X + t / 2, b - g - t / 2},
             {X, b - g}, {X - t / 2, b - g - t / 2}, {X - t / 2, a + g + t / 2}});
    };
    const double l = t / 2, r = W - t / 2, m = W / 2, top = t / 2, mid = h, low = cap - t / 2;
    auto slant = [&](bool right, bool lower, bool rising) {
      double in = t * (fine ? .1 : .45), a = (right ? m : l) + in, b = (right ? r : m) - in,
             c = (lower ? mid : top) + t * .7, e = (lower ? low : mid) - t * .7, k = t * .9;
      if (rising)
        shape({{b, c}, {b, c + k}, {a, e}, {a, e - k}});
      else
        shape({{a, c}, {b, e - k}, {b, e}, {a, c + k}});
    };
    for (; *on; on++)
      switch (*on) {
      case 'a': across(l, r, top); break;
      case 'b': down(r, top, mid); break;
      case 'c': down(r, mid, low); break;
      case 'd': across(l, r, low); break;
      case 'e': down(l, mid, low); break;
      case 'f': down(l, top, mid); break;
      case 'g': across(l, whole ? r : m, mid); break;
      case 'h': if (!whole) across(m, r, mid); break;
      case 'i': slant(false, false, false); break;
      case 'j': down(m, top, mid); break;
      case 'k': slant(true, false, true); break;
      case 'l': slant(false, true, true); break;
      case 'm': down(m, mid, low); break;
      case 'n': slant(true, true, false); break;
      case '.': {
        double a = -faces[7].track * cap * .5;
        shape({{a - t / 2, cap - t}, {a + t / 2, cap - t}, {a + t / 2, cap}, {a - t / 2, cap}});
      }
      }
  }
  static bool upload(const vise_draw_api_v1 *d, uint32_t &id, const vector<uint8_t> &p, int w, int h) {
    id = d->create_canvas(d->ctx, w, h);
    if (id && d->update_canvas(d->ctx, id, p.data(), p.size(), w * 4) !=
                  d->update_canvas(d->ctx, UINT32_MAX, p.data(), p.size(), w * 4))
      return true;
    if (id)
      d->destroy_canvas(d->ctx, id);
    id = 0;
    return false;
  }
  bool build(const vise_draw_api_v1 *d, Item &it, int face, const wstring &w, double cap,
             double gap, double lean) {
    const Face &f = faces[face];
    double total = width(face, w, cap, gap); // also measures the cap height
    int reach = f.back == Neon ? max(3, int(ceil(cap * .3))) : f.back == Outline ? max(2, int(ceil(cap * .07))) : 1;
    int side = int(ceil(cap * .55)) + reach + 2, up = int(ceil(cap * 1.75)) + reach, below = int(ceil(cap * .85)) + reach;
    int W = int(ceil(total)) + 2 * side, H = up + below;
    if (W > 2048 || H > 1024)
      return false;
    const int ss = max(2, min(f.family ? 4 : 8, int(640 / cap))); // Windows smooths its letters itself
    const size_t cells = size_t(W) * H;
    vector<float> ink(cells), ghost;
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), W * ss, -H * ss, 1, 32, BI_RGB};
    void *bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = dc ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    HFONT font = f.family ? open(f, em / (metrics[face].cap ? metrics[face].cap : em * .7) * cap * f.size * ss) : nullptr;
    const HFONT han = anyHan(w) && hanFamily() ? CreateFontW(-int(lround(HanSize * f.size * cap * ss)), 0, 0, 0, f.weight >= 600 || f.back == Outline ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, hanFamily()) : nullptr;
    bool ok = bmp && bits && (font || !f.family);
    if (ok) {
      auto oldBmp = SelectObject(dc, bmp);
      auto oldFont = font ? SelectObject(dc, font) : nullptr;
      SetGraphicsMode(dc, GM_ADVANCED);
      SetBkMode(dc, TRANSPARENT);
      SetTextColor(dc, RGB(255, 255, 255));
      SetTextAlign(dc, TA_BASELINE | TA_LEFT);
      SelectObject(dc, GetStockObject(WHITE_BRUSH));
      SelectObject(dc, GetStockObject(NULL_PEN));
      auto pass = [&](bool all, vector<float> &out) {
        if (all) // the first time it is empty
          memset(bits, 0, cells * ss * ss * 4);
        double pen = 0;
        for (wchar_t c : w) {
          // Slanted about the baseline.
          XFORM t{float(f.family ? f.stretch : 1), 0, float(-lean), 1, float((side + pen) * ss), float(up * ss)};
          SetWorldTransform(dc, &t);
          if (isHan(c) && han) {
            auto latin = SelectObject(dc, han);
            ok = TextOutW(dc, 0, 0, &c, 1) && ok;
            SelectObject(dc, latin);
          } else if (f.family)
            ok = TextOutW(dc, 0, 0, &c, 1) && ok;
          else if (auto s = all ? (c == ' ' || c == '.' ? "" : "abcdefgh") : segments(c))
            ledStroke(dc, s, 0, 0, cap * ss, cap < 20);
          pen += step(face, c) * cap + gap;
        }
        GdiFlush();
        auto src = static_cast<const uint8_t *>(bits);
        for (int y = 0; y < H; y++)
          for (int x = 0; x < W; x++) {
            int sum = 0;
            for (int j = 0; j < ss; j++) {
              auto p = src + (size_t(y * ss + j) * W * ss + x * ss) * 4 + 1;
              for (int i = 0; i < ss; i++)
                sum += p[i * 4];
            }
            out[size_t(y) * W + x] = sum / (255.f * ss * ss);
          }
      };
      pass(false, ink);
      if (f.back == Ghost && w.size() == 1 && w[0] >= '0' && w[0] <= '9') {
        ghost.resize(cells);
        pass(true, ghost);
      }
      if (oldFont)
        SelectObject(dc, oldFont);
      SelectObject(dc, oldBmp);
    }
    if (font)
      DeleteObject(font);
    if (han)
      DeleteObject(han);
    if (bmp)
      DeleteObject(bmp);
    if (dc)
      DeleteDC(dc);
    if (!ok)
      return false;
    vector<float> back;
    if (f.back == Neon) {
      vector<float> tight = ink;
      back = ink;
      blur(back, W, H, max(1, int(cap * .13)));
      blur(tight, W, H, max(1, int(cap * .045)));
      for (size_t i = 0; i < cells; i++)
        back[i] = min(1.f, back[i] * 1.15f + tight[i] * .45f);
    } else if (f.back == Outline) {
      back.resize(cells);
      double r = max(1.2, cap * .06);
      int R = int(ceil(r));
      for (int j = -R; j <= R; j++)
        for (int i = -R; i <= R; i++) {
          float edge = float(sat(r + .5 - hypot(i, j)));
          if (edge > 0)
            for (int y = max(0, -j); y < min(H, H - j); y++)
              for (int x = max(0, -i); x < min(W, W - i); x++) {
                float &o = back[size_t(y) * W + x];
                o = max(o, ink[size_t(y + j) * W + x + i] * edge);
              }
        }
    } else
      back = move(ghost);
    int x0 = W, y0 = H, x1 = -1, y1 = -1; // keep only what is drawn on
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        if (ink[size_t(y) * W + x] > .003f || (!back.empty() && back[size_t(y) * W + x] > .003f)) {
          x0 = min(x0, x), x1 = max(x1, x);
          y0 = min(y0, y), y1 = max(y1, y);
        }
    if (x1 < 0)
      return true; // a space: nothing to draw
    it.w = x1 - x0 + 1;
    it.h = y1 - y0 + 1;
    it.left = x0 - side;
    it.top = y0 - up;
    if (!sheet) {
      auto keep = [&](const vector<float> &a, vector<uint8_t> &out) {
        out.resize(size_t(it.w) * it.h);
        for (int y = 0; y < it.h; y++)
          for (int x = 0; x < it.w; x++)
            out[size_t(y) * it.w + x] = uint8_t(lround(255 * sat(a[size_t(y + y0) * W + x + x0])));
      };
      keep(ink, it.inkCover);
      if (!back.empty())
        keep(back, it.backCover);
      it.made = count += 2; // the next one is its back
      return true;
    }
    auto send = [&](const vector<float> &a, uint32_t &id) {
      vector<uint8_t> p(size_t(it.w) * it.h * 4, 255);
      for (int y = 0; y < it.h; y++)
        for (int x = 0; x < it.w; x++)
          p[(size_t(y) * it.w + x) * 4 + 3] = uint8_t(lround(255 * sat(a[size_t(y + y0) * W + x + x0])));
      return upload(d, id, p, it.w, it.h);
    };
    return send(ink, it.ink) && (back.empty() || send(back, it.back));
  }
  Item &find(const vise_draw_api_v1 *d, int face, const wstring &w, double cap, double gap, double lean) {
    char head[64];
    sprintf_s(head, "%d %.2f %.2f %.3f ", face, cap, gap, lean);
    string key = head;
    key.append((const char *)w.data(), w.size() * sizeof(wchar_t));
    auto &it = items[key];
    if (!it.used)
      it.failed = !build(d, it, face, w, cap, gap, lean);
    it.used = frame;
    return it;
  }
  // A number needs all digits sooner or later: one a frame, so none has to be made in the
  // middle of a drive, and none is dropped for not being used in a while.
  void ahead(const vise_draw_api_v1 *d, int face, double cap, double lean) {
    if (!sheet && cap >= 3)
      find(d, face, wstring(1, L"0123456789-"[frame % 11]), cap, 0, lean);
  }
  // Pixels. x: pen, y: baseline. False means the caller should draw ordinary text.
  bool draw(const vise_draw_api_v1 *d, int face, const wstring &w, double cap, double gap, double lean,
            double x, double y, Tint k, Tint glow, double alpha, bool shadow, double z) {
    if (sheet && !Label::supported(d) || cap < 3)
      return false;
    auto &it = find(d, face, w, cap, gap, lean);
    if (it.failed)
      return false;
    if (!it.ink && it.inkCover.empty())
      return true;
    // One layer: of the letter or of what is behind it.
    auto put = [&](bool back, float x, float y, float w, float h, float r, float g, float b, float a) {
      if (sheet)
        d->draw_canvas(d->ctx, back ? it.back : it.ink, x, y, w, h, r, g, b, a);
      else if (full > 0) {
        Tint ink = 0;
        ink.r = r, ink.g = g, ink.b = b;
        words[group].now.push_back({back ? &it.backCover : &it.inkCover, it.made + back, int(x), int(y), it.w, it.h, ink, float(sat(a / full))});
      }
    };
    const bool backed = it.back || !it.backCover.empty();
    const Back b = faces[face].back;
    float X = float(round(x) + it.left), Y = float(round(y) + it.top), W = float(it.w), H = float(it.h);
    if (backed && b == Outline)
      put(true, X, Y, W, H, .03f, .02f, .06f, float(alpha * .92));
    if (shadow && b != Outline) {
      float o = float(max(1., round(z)));
      put(false, X + o, Y + o, W, H, 0, 0, 0, float(alpha * (b == Neon ? .6 : .45)));
    }
    if (backed && b != Outline) {
      // White neon takes the glow color; colored neon glows in its own.
      Tint g = b == Neon && max({k.r, k.g, k.b}) - min({k.r, k.g, k.b}) < .12f ? glow : k;
      put(true, X, Y, W, H, g.r, g.g, g.b,
          float(alpha * (b == Ghost ? .1 : cap < 20 ? .5 : .95)));
    }
    if (b == Neon) { // the tube itself burns nearly white
      float t = cap < 20 ? .2f : .45f;
      k.r += (1 - k.r) * t, k.g += (1 - k.g) * t, k.b += (1 - k.b) * t;
    }
    put(false, X, Y, W, H, k.r, k.g, k.b, float(alpha));
    if (!sheet) {
      const bool outline = backed && b == Outline;
      backing.dab(outline ? it.backCover : it.inkCover, it.made + outline, int(X), int(Y), it.w, it.h);
    }
    return true;
  }
  // Once a frame. Sizes that a slider passed through and old street names go.
  void sweep(const vise_draw_api_v1 *d) {
    ++frame;
    if (frame % 120 && items.size() < most)
      return;
    for (auto i = items.begin(); i != items.end();)
      if (i->second.used + (items.size() < most ? 1800 : sheet ? 2 : 12) < frame) {
        if (i->second.ink)
          d->destroy_canvas(d->ctx, i->second.ink);
        if (i->second.back)
          d->destroy_canvas(d->ctx, i->second.back);
        i = items.erase(i);
      } else
        ++i;
  }
  size_t canvases() const {
    size_t n = 0;
    for (auto &i : items)
      n += !!i.second.ink + !!i.second.back;
    for (auto &w : words)
      n += !!w.slate.id;
    return n;
  }
} type;
