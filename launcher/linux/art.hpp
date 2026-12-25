// The launcher's pictures, made on this PC from the player's own game: its logo, the select screen's Earth and Goku, and the main menu's clouds.
// They belong to the game, so they are never passed on with the launcher. The Linux twin of launcher/Art.cs.
#pragma once
#include <cmath>
#include <functional>
#include <stdexcept>
#include "native.hpp"

namespace sdbz::art {
struct Pic { int w = 0, h = 0; std::vector<std::uint8_t> p; };   // RGBA
using Mask = std::vector<char>;

inline string folder() { return root + "/launcher/art"; }
inline const char *names[] = {"space", "goku", "clouds", "logo"};
inline bool load(const string &f, Pic &p) { std::ifstream i(f, std::ios::binary); string m; i >> m >> p.w >> p.h; if (!i || m != "SDBZRGBA" || p.w < 1 || p.h < 1 || p.w > 8000 || p.h > 8000) return false; i.get(); p.p.resize((size_t)p.w * p.h * 4); return (bool)i.read((char *)p.p.data(), p.p.size()); }
inline void save(const Pic &p, const string &f) { std::ofstream o(f + ".part", std::ios::binary); o << "SDBZRGBA " << p.w << " " << p.h << "\n"; o.write((const char *)p.p.data(), p.p.size()); o.close(); if (!o.fail()) fs::rename(f + ".part", f); }
inline bool complete() { for (auto n : names) if (!exists(folder() + "/" + n + ".rgba")) return false; return true; }

inline Pic frame(const string &f) {
    std::ifstream i(f, std::ios::binary); string m; int top = 0; Pic p; i >> m >> p.w >> p.h >> top; i.get(); if (!i || m != "P6") throw std::runtime_error("the game made no pictures");
    std::vector<std::uint8_t> d((size_t)p.w * p.h * 3); i.read((char *)d.data(), d.size()); p.p.resize((size_t)p.w * p.h * 4);
    for (size_t k = 0; k < d.size() / 3; ++k) { for (int c = 0; c < 3; ++c) p.p[k * 4 + c] = d[k * 3 + c]; p.p[k * 4 + 3] = 255; }
    return p;
}
inline Pic part(const Pic &p, int x, int y, int w, int h) { Pic r{w, h, std::vector<std::uint8_t>((size_t)w * h * 4)}; for (int k = 0; k < h; ++k) std::memcpy(&r.p[(size_t)k * w * 4], &p.p[((size_t)(y + k) * p.w + x) * 4], (size_t)w * 4); return r; }
inline Pic mirror(const Pic &p) { Pic r = p; for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) std::memcpy(&r.p[((size_t)y * p.w + x) * 4], &p.p[((size_t)y * p.w + p.w - 1 - x) * 4], 4); return r; }
// Every new dot is the mean of what it covers, see-through parts counting less.
inline Pic size(const Pic &p, int W, int H) {
    auto weights = [](int from, int to) { std::vector<std::vector<std::pair<int, float>>> r(to); const double s = (double)from / to, reach = std::max(1.0, s);
        for (int k = 0; k < to; ++k) { const double c = (k + .5) * s - .5; float sum = 0; for (int q = (int)std::floor(c - reach); q <= (int)std::ceil(c + reach); ++q) { const float v = (float)std::max(0.0, 1 - std::fabs(q - c) / reach); if (v > 0) { r[k].push_back({std::clamp(q, 0, from - 1), v}); sum += v; } } for (auto &q : r[k]) q.second /= sum; } return r; };
    const auto wx = weights(p.w, W), wy = weights(p.h, H); std::vector<float> t((size_t)W * p.h * 4);
    for (int y = 0; y < p.h; ++y) for (int x = 0; x < W; ++x) for (auto &q : wx[x]) { const std::uint8_t *s = &p.p[((size_t)y * p.w + q.first) * 4]; float *o = &t[((size_t)y * W + x) * 4]; const float a = s[3] * q.second; o[0] += s[0] * a; o[1] += s[1] * a; o[2] += s[2] * a; o[3] += a; }
    Pic r{W, H, std::vector<std::uint8_t>((size_t)W * H * 4)};
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { float o[4] = {}; for (auto &q : wy[y]) for (int c = 0; c < 4; ++c) o[c] += t[((size_t)q.first * W + x) * 4 + c] * q.second; std::uint8_t *d = &r.p[((size_t)y * W + x) * 4]; for (int c = 0; c < 3; ++c) d[c] = (std::uint8_t)std::clamp(o[3] > 0 ? o[c] / o[3] + .5f : 0.f, 0.f, 255.f); d[3] = (std::uint8_t)std::clamp(o[3] + .5f, 0.f, 255.f); }
    return r;
}

inline Mask grow(Mask a, int w, int h, int r, bool more) {   // more: every spot gets r bigger, otherwise r smaller
    for (int turn = 0; turn < 2; ++turn) {
        Mask o(a.size());
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { bool v = !more; for (int k = -r; k <= r && v != more; ++k) { const int xx = turn ? x : x + k, yy = turn ? y + k : y; if (xx >= 0 && yy >= 0 && xx < w && yy < h && (bool)a[(size_t)yy * w + xx] == more) v = more; } o[(size_t)y * w + x] = v; }
        a.swap(o);
    }
    return a;
}
inline std::vector<int> spot(const Mask &a, Mask &seen, int w, int h, int from, bool what) {
    std::vector<int> all{from}; seen[from] = 1; auto go = [&](int k) { if (!seen[k] && (bool)a[k] == what) { seen[k] = 1; all.push_back(k); } };
    for (size_t n = 0; n < all.size(); ++n) { const int k = all[n], x = k % w; if (x > 0) go(k - 1); if (x < w - 1) go(k + 1); if (k >= w) go(k - w); if (k < w * (h - 1)) go(k + w); }
    return all;
}
inline Mask filled(const Mask &a, int w, int h) {   // everything that cannot be reached from the border from outside
    Mask seen(a.size()); for (int k = 0; k < (int)a.size(); ++k) if ((k % w == 0 || k % w == w - 1 || k < w || k >= w * (h - 1)) && !a[k] && !seen[k]) spot(a, seen, w, h, k, false);
    for (auto &s : seen) s = !s; return seen;
}
inline Mask biggest(const Mask &a, int w, int h) {
    Mask seen(a.size()), r(a.size()); std::vector<int> best; for (int k = 0; k < (int)a.size(); ++k) if (a[k] && !seen[k]) { auto s = spot(a, seen, w, h, k, true); if (s.size() > best.size()) best.swap(s); }
    if (best.size() < a.size() / 50) throw std::runtime_error("a picture could not be cut out"); for (int k : best) r[k] = 1; return r;
}
inline std::vector<float> blur(std::vector<float> a, int w, int h, double sigma) {
    const int r = (int)std::ceil(sigma * 3); std::vector<float> g(2 * r + 1); float sum = 0; for (int k = -r; k <= r; ++k) sum += g[k + r] = (float)std::exp(-k * k / (2 * sigma * sigma));
    for (int turn = 0; turn < 2; ++turn) { std::vector<float> o(a.size()); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { float s = 0; for (int k = -r; k <= r; ++k) s += g[k + r] * (turn ? a[(size_t)std::clamp(y + k, 0, h - 1) * w + x] : a[(size_t)y * w + std::clamp(x + k, 0, w - 1)]); o[(size_t)y * w + x] = s / sum; } a.swap(o); }
    return a;
}
inline Pic soft(Pic p, const Mask &keep, double edge) {
    const auto a = blur(std::vector<float>(keep.begin(), keep.end()), p.w, p.h, edge); int l = p.w, t = p.h, r = -1, b = -1;
    for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) { const size_t k = (size_t)y * p.w + x; if ((p.p[k * 4 + 3] = (std::uint8_t)(a[k] * 255 + .5f))) { l = std::min(l, x); r = std::max(r, x); t = std::min(t, y); b = std::max(b, y); } }
    if (r < 0) throw std::runtime_error("a picture is empty"); return part(p, l, t, r - l + 1, b - t + 1);
}

// Goku is what differs between the select screen with him and without.
inline Pic goku(const Pic &on, const Pic &off) {
    const int w = on.w, h = on.h; Mask m((size_t)w * h);
    for (size_t k = 0; k < m.size(); ++k) { int d = 0; for (int c = 0; c < 3; ++c) d = std::max(d, std::abs(on.p[k * 4 + c] - off.p[k * 4 + c])); m[k] = d > 10; }
    m = grow(grow(m, w, h, 2, true), w, h, 2, false); Mask seen(m.size()), him(m.size(), 1);
    for (int k = 0; k < (int)m.size(); ++k) if (!m[k] && !seen[k]) { auto gap = spot(m, seen, w, h, k, false); if (gap.size() > 1500) for (int q : gap) him[q] = 0; }   // small ones only have the same colour
    m = biggest(grow(grow(him, w, h, 3, false), w, h, 3, true), w, h); return mirror(soft(on, grow(m, w, h, 1, false), .9));
}
// The emblem: its red frame, black drawing and white edges stop the rock around it from being taken along.
inline Pic logo(const Pic &title) {
    const Pic t = part(title, 440, 60, 1100, 1050); const int w = t.w, h = t.h; Mask m((size_t)w * h);
    for (size_t k = 0; k < m.size(); ++k) { const int r = t.p[k * 4], g = t.p[k * 4 + 1], b = t.p[k * 4 + 2]; const double l = .299 * r + .587 * g + .114 * b; m[k] = (r > 90 && g < 50) || l < 34 || l > 222; }
    m = filled(grow(m, w, h, 1, true), w, h); m = grow(grow(m, w, h, 4, false), w, h, 4, true); return soft(t, biggest(m, w, h), 1);
}
// The golden clouds along the bottom of the main menu: from the bottom up to where the gold ends.
inline Pic clouds(const Pic &menu) {
    const Pic c = part(menu, 0, 1000, 1920, 440); const int w = c.w, h = c.h; std::vector<float> m((size_t)w * h);
    for (int x = 0; x < w; ++x) {
        int top = h - 1, miss = 0;
        for (int y = h - 1; y >= 0 && miss < 5; --y) { const std::uint8_t *q = &c.p[((size_t)y * w + x) * 4]; const int r = q[0], g = q[1], b = q[2]; if ((r > 165 && r - b > 85 && g > 95) || (r > 150 && r - b > 100 && g < 130)) { top = y; miss = 0; } else ++miss; }
        for (int y = top; y < h; ++y) m[(size_t)y * w + x] = 1;
    }
    m = blur(m, w, h, 6); Mask k(m.size()); for (size_t q = 0; q < m.size(); ++q) k[q] = m[q] > .5f; return soft(c, k, .8);   // no thin spikes
}

// empty when it worked, otherwise what went wrong
inline string make(const string &iso) {
    const string shots = root + "/games/sdbz/shots/art"; std::error_code e; string bad; auto shot = [&](int n) { char t[32]; std::snprintf(t, sizeof t, "/frame_%05d.ppm", n); return shots + t; };
    try {
        fs::remove_all(shots, e); fs::create_directories(shots); fs::create_directories(folder());
        write(shots + "/settings.ini", "[recomp]\nresolution = 1920x1440\nscreen_mode = Windowed\naspect = 4:3\nfps = 30\nretime = Off\ngsdx_api = Auto\n");
        // the game always runs the same way from an empty memory card, so these steps are the same moments on every PC
        std::vector<string> a{exe(), "games/sdbz/disc/SLUS_214.42", "--disc", iso, "--ntsc", "--memcard", "games/sdbz/shots/art/card.ps2", "--frames", "2716", "--frames-dir", "games/sdbz/shots/art", "--frame-every", "210"};
        for (int n : {360, 480, 680, 800, 920, 2420, 2640}) { a.push_back("--press"); a.push_back(std::to_string(n) + ":cross:6"); }
        for (int n : {1700, 1860, 2020, 2180}) { a.push_back("--press"); a.push_back(std::to_string(n) + ":start:6"); }
        Env m = game_environment(); m["PS2_FRAME_RANGE"] = "2712,2714"; m["PS2_GS"] = "off"; m["PS2_SETTINGS"] = shots + "/settings.ini";
        const pid_t id = launch(a, environment(m, false), shots + "/log.txt", nullptr, true); if (id < 0) throw std::runtime_error("the game did not start");
        for (int k = 0;; ++k) { int s; if (waitpid(id, &s, WNOHANG) == id) break; if (k > 3000) { stop_group(id); waitpid(id, &s, 0); throw std::runtime_error("the game took too long"); } usleep(100000); }
        auto full = [&](int n) { Pic p = frame(shot(n)); return p.w == 1920 && p.h == 1440 ? p : size(p, 1920, 1440); };
        const Pic without = full(2714), g = goku(full(2712), without), c = clouds(full(2310)), l = logo(full(2100));
        save(size(part(mirror(without), 0, 130, 1920, 1125), 1680, 984), folder() + "/space.rgba");   // Earth to the right, behind Goku
        save(size(g, g.w * 2 / 3, g.h * 2 / 3), folder() + "/goku.rgba"); save(size(c, 1680, c.h * 1680 / c.w), folder() + "/clouds.rgba"); save(size(l, l.w * 2 / 3, l.h * 2 / 3), folder() + "/logo.rgba");
        if (!complete()) bad = "a picture is missing";
    } catch (const std::exception &x) { bad = x.what(); }
    for (int n = 210; n < 2720; ++n) fs::remove(shot(n), e);
    fs::remove(shots + "/card.ps2", e); return bad;
}
}
