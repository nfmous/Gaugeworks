// The menu in other languages. L() gives the wording, Han draws it: VISE's own text has only
// Latin letters. Included once by hud.cpp, after fonts.hpp. Needs /utf-8.
// How to add a language: LANGUAGES.md.
#pragma once
static_assert(sizeof("语") == 4, "compile with /utf-8");

// Text with Chinese letters, by Windows. The lines on screen share one canvas and each is drawn
// through a window onto its part of it, so any color and place comes without a new picture.
// While the menu is in English only the Language row has any; that is drawn as rectangles, and
// takes no canvas from other mods.
struct Han {
  static constexpr int Side = 1024, Largest = 40; // the largest letters drawn, then they are stretched
  struct Font {
    HFONT font = nullptr;
    int up = 0, tall = 0;
    map<wchar_t, int> advance;
  };
  struct Part { // of a line, as wide as fits
    int x = 0, y = 0, w = 0, from = 0; // in the picture; from the start of the line
    vector<uint8_t> cover;
    vector<Piece> pieces;
  };
  struct Line {
    vector<Part> parts;
    int h = 0;
    bool placed = false;
    uint64_t used = 0;
  };
  struct Put {
    Line *line;
    double x, y, scale, top, end;
    Tint ink;
    float alpha;
  };
  map<pair<int, int>, Font> fonts;
  map<string, Line> lines;
  vector<Put> puts;
  vector<uint8_t> picture;
  const wchar_t *family = nullptr;
  bool looked = false, dirty = false;
  uint32_t id = 0;
  int penX = 0, penY = 0, row = 0, lost = 0, uploads = 0;
  uint64_t frame = 0;
  enum Trouble { None, NoFont, NoRoom, OldHost } trouble = None;
  chrono::steady_clock::time_point again{};

  static bool in(const string &s) { // is there a letter VISE cannot draw?
    return any_of(s.begin(), s.end(), [](char c) { return uint8_t(c) >= 0xE3; });
  }
  static HDC paper() {
    static HDC dc = CreateCompatibleDC(nullptr);
    return dc;
  }
  static HFONT open(const wchar_t *name, int em, int weight) {
    return CreateFontW(-em, 0, 0, 0, weight ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, name);
  }
  bool hasFont() {
    if (looked)
      return family;
    looked = true;
    for (const wchar_t *name : {L"Microsoft YaHei UI", L"Microsoft YaHei", L"SimSun", L"Microsoft JhengHei UI"}) {
      HFONT f = open(name, 20, 0);
      auto old = SelectObject(paper(), f);
      wchar_t got[LF_FACESIZE]{};
      GetTextFaceW(paper(), LF_FACESIZE, got);
      WORD glyphs[4]{};
      const bool real = !_wcsicmp(got, name) && GetGlyphIndicesW(paper(), L"语简转挡", 4, glyphs, GGI_MARK_NONEXISTING_GLYPHS) == 4 &&
                        none_of(begin(glyphs), end(glyphs), [](WORD g) { return g == 0xffff; });
      SelectObject(paper(), old);
      DeleteObject(f);
      if (real) {
        family = name;
        break;
      }
    }
    return family;
  }
  // Before the menu is drawn: can all of it be in Chinese?
  bool ready(const vise_draw_api_v1 *d, bool rich) {
    if (!hasFont())
      return trouble = NoFont, false;
    if (!rich || !Label::supported(d))
      return trouble = OldHost, false;
    if (!id) {
      if (chrono::steady_clock::now() < again)
        return false;
      id = d->create_canvas(d->ctx, Side, Side);
      if (!id)
        return noRoom(d);
      picture.assign(size_t(Side) * Side * 4, 255);
      forget();
    }
    trouble = None;
    return true;
  }
  bool noRoom(const vise_draw_api_v1 *d) {
    close(d);
    again = chrono::steady_clock::now() + chrono::seconds(10);
    trouble = NoRoom;
    return false;
  }
  void close(const vise_draw_api_v1 *d) {
    if (id)
      d->destroy_canvas(d->ctx, id);
    id = 0;
    picture = {};
    forget();
  }
  void forget() { // nothing is in the picture any more
    penX = penY = row = 0;
    dirty = true;
    for (size_t i = 3; i < picture.size(); i += 4)
      picture[i] = 0;
    for (auto &l : lines)
      l.second.placed = false;
  }
  // Smaller letters than this run together in bold.
  static int em(double size) { return clamp(int(lround(size * .95)), 8, Largest); }
  static double scale(double size) { return max(1., size * .95 / Largest); }
  Font &font(int em, int weight) {
    auto &f = fonts[{em, weight}];
    if (!f.font) {
      f.font = open(family, em, weight);
      auto old = SelectObject(paper(), f.font);
      TEXTMETRICW t{};
      GetTextMetricsW(paper(), &t);
      f.up = t.tmAscent, f.tall = t.tmHeight;
      SelectObject(paper(), old);
    }
    return f;
  }
  int step(Font &f, wchar_t c) {
    auto found = f.advance.find(c);
    if (found == f.advance.end()) {
      auto old = SelectObject(paper(), f.font);
      SIZE z{};
      GetTextExtentPoint32W(paper(), &c, 1, &z);
      SelectObject(paper(), old);
      found = f.advance.emplace(c, int(z.cx)).first;
    }
    return found->second;
  }
  double width(const string &s, double size, int weight) { // in pixels
    if (!hasFont())
      return 0;
    auto &f = font(em(size), weight);
    int sum = 0;
    for (wchar_t c : widen(s))
      sum += step(f, c);
    return sum * scale(size);
  }
  Line &line(const string &s, int em, int weight) {
    auto &l = lines[to_string(em) + (weight ? "b " : " ") + s];
    if (l.parts.empty()) {
      auto &f = font(em, weight);
      const wstring w = widen(s);
      l.h = f.tall;
      int from = 0;
      for (size_t i = 0; i < w.size();) {
        Part p;
        p.from = from;
        wstring some;
        for (; i < w.size() && p.w + step(f, w[i]) <= Side - 2; i++)
          p.w += step(f, w[i]), some += w[i];
        from += p.w;
        draw(f, some, p);
        l.parts.push_back(move(p));
      }
    }
    l.used = frame;
    return l;
  }
  static void draw(const Font &f, const wstring &s, Part &p) {
    p.cover.assign(size_t(p.w) * f.tall, 0);
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), p.w, -f.tall, 1, 32, BI_RGB};
    void *bits = nullptr;
    HBITMAP bmp = CreateDIBSection(paper(), &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp)
      return;
    auto oldBmp = SelectObject(paper(), bmp);
    auto oldFont = SelectObject(paper(), f.font);
    SetBkMode(paper(), TRANSPARENT);
    SetTextColor(paper(), RGB(255, 255, 255));
    TextOutW(paper(), 0, 0, s.data(), int(s.size()));
    GdiFlush();
    for (size_t i = 0; i < p.cover.size(); i++)
      p.cover[i] = static_cast<const uint8_t *>(bits)[i * 4 + 1];
    SelectObject(paper(), oldFont);
    SelectObject(paper(), oldBmp);
    DeleteObject(bmp);
  }
  // Pixels; cy is the middle, and nothing is drawn above top or below end.
  void text(double x, double cy, const string &s, double size, Tint ink, int weight, int align, double alpha, double top, double end) {
    if (!hasFont() || s.empty() || alpha <= 0)
      return;
    const int e = em(size);
    const double z = scale(size);
    if (align)
      x -= width(s, size, weight) / (align == 2 ? 1 : 2);
    auto &l = line(s, e, weight);
    // A Chinese letter's middle is .38 of its size above the baseline.
    puts.push_back({&l, round(x), round(cy - (font(e, weight).up - .36 * e) * z), z, top, end, ink, float(alpha)});
  }
  bool place(Line &l) {
    if (l.placed)
      return true;
    for (auto &p : l.parts) {
      if (penX + p.w + 2 > Side)
        penX = 0, penY += row, row = 0;
      if (penY + l.h + 2 > Side)
        return false;
      p.x = penX + 1, p.y = penY + 1;
      penX += p.w + 2, row = max(row, l.h + 2);
      for (int y = 0; y < l.h; y++)
        for (int x = 0; x < p.w; x++)
          picture[(size_t(p.y + y) * Side + p.x + x) * 4 + 3] = p.cover[size_t(y) * p.w + x];
    }
    dirty = true;
    return l.placed = true;
  }
  // Once a frame, after everything else: text is always on top.
  // rich: may use the canvas; else rectangles.
  void show(const vise_draw_api_v1 *d, bool rich) {
    ++frame;
    if (id && rich && !puts.empty()) {
      auto all = [&] {
        for (auto &p : puts)
          if (!place(*p.line))
            return false;
        return true;
      };
      if (!all()) { // full of what was seen before: start again with what is on screen
        forget();
        lost += !all();
      }
      if (dirty) {
        // As in Label: which value means success is found out with a canvas that cannot exist.
        if (d->update_canvas(d->ctx, id, picture.data(), picture.size(), Side * 4) ==
            d->update_canvas(d->ctx, UINT32_MAX, picture.data(), picture.size(), Side * 4))
          noRoom(d);
        dirty = false, uploads++;
      }
    }
    for (auto &p : puts)
      for (auto &q : p.line->parts) {
        const double x = p.x + round(q.from * p.scale), w = q.w * p.scale, top = max(p.y, p.top), end = min(p.y + p.line->h * p.scale, p.end);
        if (end <= top)
          continue;
        if (id && rich && p.line->placed) {
          d->push_clip_rect(d->ctx, float(x), float(top), float(w), float(end - top));
          d->draw_canvas(d->ctx, id, float(x - q.x * p.scale), float(p.y - q.y * p.scale), float(Side * p.scale), float(Side * p.scale), p.ink.r, p.ink.g, p.ink.b, p.alpha);
          d->pop_clip_rect(d->ctx);
          continue;
        }
        if (q.pieces.empty()) {
          Mix mix;
          mix.clear(q.w, p.line->h);
          for (int j = 0, i = 0; j < mix.h; j++)
            for (int k = 0; k < mix.w; k++, i++)
              if (q.cover[i])
                mix.add(k, j, Tint(0xffffff), q.cover[i] / 255.f);
          q.pieces = mix.pieces();
        }
        for (auto &n : q.pieces) {
          const double y = max(top, p.y + n.y * p.scale), Y = min(end, p.y + (n.y + n.h) * p.scale);
          if (Y > y)
            d->draw_rect(d->ctx, float(x + n.x * p.scale), float(y), float(n.w * p.scale), float(Y - y), p.ink.r, p.ink.g, p.ink.b, p.alpha * n.a, 0);
        }
      }
    puts.clear();
    if (frame % 600 == 0) // what was not seen for a while; its place in the picture goes with the next start
      for (auto i = lines.begin(); i != lines.end();)
        i = i->second.used + 3600 < frame ? lines.erase(i) : next(i);
  }
} han;
const wchar_t *hanFamily() { return han.hasFont() ? han.family : nullptr; }

struct Phrase {
  const char *en, *said;
};
#include "chinese.hpp"
#include "french.hpp"
#include "spanish.hpp"
struct Tongue {
  const char *name; // in itself, so that anyone finds theirs
  const Phrase *phrases, *phrasesEnd, *spoken, *spokenEnd;
};
enum { English, Chinese };
// By the setting Language: new ones go to the end, as the number is what players have saved.
const Tongue tongues[] = {
    {"English"},
    {"简体中文", begin(chinesePhrases), end(chinesePhrases), begin(chineseSpoken), end(chineseSpoken)},
    {"Français", begin(frenchPhrases), end(frenchPhrases), begin(frenchSpoken), end(frenchSpoken)},
    {"Español", begin(spanishPhrases), end(spanishPhrases), begin(spanishSpoken), end(spanishSpoken)},
};
constexpr int tongueCount = int(size(tongues));
int tongue = English; // of the menu, this frame
const char *inTongue(int which, string_view s) {
  static const auto all = [] {
    array<unordered_map<string_view, const char *>, tongueCount> m;
    for (int i = 0; i < tongueCount; i++)
      for (auto p = tongues[i].phrases; p != tongues[i].phrasesEnd; p++)
        m[i][p->en] = p->said;
    return m;
  }();
  auto found = all[which].find(s);
  return found == all[which].end() ? nullptr : found->second;
}
const char *L(const char *s) {
  const char *other = inTongue(tongue, s);
  return other ? other : s;
}
string L(const string &s) { return L(s.c_str()); }
// The words on the speedometer itself. They need no canvas, so they can be in Chinese when the
// menu cannot.
string W(const string &s) {
  const int which = int(V(Language));
  if (which != Chinese || han.hasFont())
    for (auto p = tongues[which].spoken; p != tongues[which].spokenEnd; p++)
      if (s == p->en)
        return p->said;
  return s;
}
// The wording with something put in at every %s.
string L(const char *s, initializer_list<string> with) {
  string out = L(s);
  size_t at = 0;
  for (auto &w : with)
    if ((at = out.find("%s", at)) != string::npos)
      out.replace(at, 2, w), at += w.size();
  return out;
}
