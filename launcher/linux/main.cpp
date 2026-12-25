// Launcher for the native Linux build of Super Dragon Ball Z in this folder. Mouse, keyboard or controller.
//   SDBZLauncher --prepare --game=<disc.iso>   builds the game, says "progress 0.4 Text" as it goes
//   SDBZLauncher --play --game <disc.iso>      starts the game directly and waits for it
//   SDBZLauncher --menu --game <disc.iso>      this launcher's own window, at the ONLINE page
// The Linux twin of launcher/Launcher.cs. Build: launcher/linux/build.sh
#include <atomic>
#include <functional>
#include <memory>
#include <random>
#include <thread>
#include <SDL.h>
#include "art.hpp"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "stb_truetype.h"
#pragma clang diagnostic pop

using namespace sdbz;
namespace {
constexpr int W = 1120, H = 656, Z = 2;   // drawn Z times as large, then made smaller: smooth edges
constexpr long kCardBytes = 8650752;
using P = SDL_FPoint;
struct Box { float x, y, w, h; bool in(P p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; } };
SDL_Color rgb(int v, int a = 255) { return {(Uint8)(v >> 16), (Uint8)(v >> 8), (Uint8)v, (Uint8)a}; }
const SDL_Color kWhite = rgb(0xffffff), kInk = rgb(0x1c0a2c), kGold1 = rgb(0xffd84a), kGold2 = rgb(0xf79a10), kPurple1 = rgb(0x7a1e9c), kPurple2 = rgb(0x4a0e63), kRed = rgb(0xe8161c), kCream = rgb(0xfffaeb), kBrown = rgb(0x2a1408);

SDL_Window *window; SDL_Renderer *ren; SDL_Texture *stage; bool motion = true; double now_s = 0;

// ---- drawing ----

SDL_Color mix(SDL_Color a, SDL_Color b, float t) { auto m = [&](int x, int y) { return (Uint8)(x + (y - x) * t); }; return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)}; }
// Corner after corner, seen from the middle; the colour goes from `top` to `bottom`.
void shape(const std::vector<P> &p, SDL_Color top, SDL_Color bottom) {
    float t = 1e9f, b = -1e9f, cx = 0, cy = 0; for (P q : p) { t = std::min(t, q.y); b = std::max(b, q.y); cx += q.x / p.size(); cy += q.y / p.size(); }
    auto v = [&](P q) { return SDL_Vertex{{q.x * Z, q.y * Z}, mix(top, bottom, b > t ? (q.y - t) / (b - t) : 0), {0, 0}}; };
    std::vector<SDL_Vertex> o{v({cx, cy})}; std::vector<int> i; for (size_t k = 0; k < p.size(); ++k) { o.push_back(v(p[k])); i.insert(i.end(), {0, (int)k + 1, (int)((k + 1) % p.size()) + 1}); }
    SDL_RenderGeometry(ren, nullptr, o.data(), (int)o.size(), i.data(), (int)i.size());
}
void rect(Box b, SDL_Color c) { shape({{b.x, b.y}, {b.x + b.w, b.y}, {b.x + b.w, b.y + b.h}, {b.x, b.y + b.h}}, c, c); }
void round(Box b, float r, SDL_Color top, SDL_Color bottom) {
    r = std::min({r, b.w / 2, b.h / 2}); std::vector<P> p;
    for (int c = 0; c < 4; ++c) for (int k = 0; k <= 8; ++k) { const float a = (float)(M_PI + c * M_PI / 2 + k * M_PI / 16), x = c == 1 || c == 2 ? b.x + b.w - r : b.x + r, y = c < 2 ? b.y + r : b.y + b.h - r; p.push_back({x + r * cosf(a), y + r * sinf(a)}); }
    shape(p, top, bottom);
}
void framed(Box b, float r, float edge, SDL_Color line, SDL_Color top, SDL_Color bottom) { round(b, r, line, line); round({b.x + edge, b.y + edge, b.w - 2 * edge, b.h - 2 * edge}, r - edge, top, bottom); }
void disc(float x, float y, float r, SDL_Color top, SDL_Color bottom) { std::vector<P> p; for (int k = 0; k < 40; ++k) p.push_back({x + r * sinf(k * (float)M_PI / 20), y - r * cosf(k * (float)M_PI / 20)}); shape(p, top, bottom); }
void star(float x, float y, float r, SDL_Color c) { std::vector<P> p; for (int k = 0; k < 10; ++k) { const float a = k * (float)M_PI / 5, l = k % 2 ? r * .42f : r; p.push_back({x + l * sinf(a), y - l * cosf(a)}); } shape(p, c, c); }

// A Dragon Ball with one to seven stars.
void ball(float x, float y, float size, int stars, int alpha = 255) {
    static const std::vector<std::vector<float>> places{{0, 0}, {-.2f, -.14f, .2f, .14f}, {0, -.24f, -.23f, .16f, .23f, .16f}, {-.2f, -.2f, .22f, -.18f, -.22f, .2f, .2f, .22f}, {0, 0, -.28f, -.22f, .28f, -.22f, -.24f, .26f, .24f, .26f}, {0, -.3f, 0, .32f, -.29f, -.13f, .29f, -.13f, -.27f, .18f, .27f, .18f}, {0, 0, 0, -.33f, 0, .33f, -.3f, -.16f, .3f, -.16f, -.3f, .17f, .3f, .17f}};
    disc(x, y, size / 2, rgb(0x4a1a00, alpha), rgb(0x4a1a00, alpha)); disc(x, y, size * .445f, rgb(0xffd860, alpha), rgb(0xe06408, alpha));
    const float q = size * (stars == 1 ? .25f : stars < 4 ? .155f : .125f); const auto &p = places[std::clamp(stars, 1, 7) - 1];
    for (size_t k = 0; k < p.size(); k += 2) star(x + p[k] * size, y + p[k + 1] * size, q, rgb(0xd41a12, alpha));
    disc(x - size * .17f, y - size * .29f, size * .07f, rgb(0xfffff0, alpha * 2 / 3), rgb(0xfffff0, alpha / 3));
}

struct Image { SDL_Texture *t = nullptr; int w = 0, h = 0; } pics[4];
void load_pictures() {
    for (int k = 0; k < 4; ++k) {
        if (pics[k].t) SDL_DestroyTexture(pics[k].t); pics[k] = {}; art::Pic p; if (!art::load(art::folder() + "/" + art::names[k] + ".rgba", p)) continue;
        SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, p.w, p.h); if (!t) continue;
        SDL_UpdateTexture(t, nullptr, p.p.data(), p.w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear); pics[k] = {t, p.w, p.h};
    }
}
void picture(const Image &i, Box b, int alpha = 255) { if (!i.t) return; SDL_SetTextureAlphaMod(i.t, (Uint8)alpha); const SDL_FRect r{b.x * Z, b.y * Z, b.w * Z, b.h * Z}; SDL_RenderCopyF(ren, i.t, nullptr, &r); }

// ---- lettering: Roboto, which comes with the graphics program ----

string font_data; stbtt_fontinfo font; bool have_font = false;
enum Style { kPlain, kBold, kTitle };   // kTitle: thick, leaning and narrow, with an outline, as in the game's menus
struct Word { SDL_Texture *fill = nullptr, *line = nullptr; float w = 0, h = 0, pad = 0; };
std::map<string, Word> words;
std::vector<int> letters(const string &s) {
    std::vector<int> r;
    for (size_t i = 0; i < s.size();) { const unsigned char c = s[i]; const int n = c < 0x80 ? 1 : c >> 5 == 6 ? 2 : c >> 4 == 14 ? 3 : c >> 3 == 30 ? 4 : 1; int v = n == 1 ? (c < 0x80 ? c : '?') : c & (0xff >> (n + 1)); for (int k = 1; k < n && i + k < s.size(); ++k) v = v << 6 | (s[i + k] & 63); r.push_back(v); i += n; }
    return r;
}
float narrow(Style s) { return s == kTitle ? .84f : 1.f; }
float width(const string &s, float size, Style style) {
    if (!have_font) return 0; const float k = stbtt_ScaleForMappingEmToPixels(&font, size); float x = 0; const auto l = letters(s);
    for (size_t i = 0; i < l.size(); ++i) { int a, b; stbtt_GetCodepointHMetrics(&font, l[i], &a, &b); x += a * k; if (i + 1 < l.size()) x += k * stbtt_GetCodepointKernAdvance(&font, l[i], l[i + 1]); if (style != kPlain) x += size * .02f; }
    return x * narrow(style);
}
std::vector<Uint8> thicker(const std::vector<Uint8> &a, int w, int h, float r) {
    const int n = (int)std::ceil(r); std::vector<Uint8> o(a.size());
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const int v = a[(size_t)y * w + x]; if (!v) continue;
        for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) { const float c = std::clamp(r + .5f - sqrtf((float)(i * i + j * j)), 0.f, 1.f); const int xx = x + i, yy = y + j; if (c > 0 && xx >= 0 && yy >= 0 && xx < w && yy < h) { Uint8 &q = o[(size_t)yy * w + xx]; q = std::max(q, (Uint8)(v * c)); } } }
    return o;
}
SDL_Texture *texture(const std::vector<Uint8> &a, int w, int h) {
    std::vector<Uint8> d((size_t)w * h * 4, 255); for (size_t k = 0; k < a.size(); ++k) d[k * 4 + 3] = a[k];
    SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h); if (t) { SDL_UpdateTexture(t, nullptr, d.data(), w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear); } return t;
}
const Word &word(const string &s, float size, Style style) {
    const string key = std::to_string((int)(size * 10)) + "/" + std::to_string(style) + "/" + s; auto f = words.find(key); if (f != words.end()) return f->second;
    if (words.size() > 500) { for (auto &w : words) { if (w.second.fill) SDL_DestroyTexture(w.second.fill); if (w.second.line) SDL_DestroyTexture(w.second.line); } words.clear(); }
    Word o; const float px = size * Z, k = stbtt_ScaleForMappingEmToPixels(&font, px), lean = style == kTitle ? .2f : 0, edge = style == kTitle ? px * .1f : 0, fat = style == kPlain ? 0 : style == kBold ? px * .022f : px * .055f;
    int up, down, gap; stbtt_GetFontVMetrics(&font, &up, &down, &gap); const int pad = (int)std::ceil(edge + fat + 2), h = (int)std::ceil((up - down) * k) + 2 * pad, base = pad + (int)std::ceil(up * k), w = (int)std::ceil(width(s, px, style) + lean * h) + 2 * pad + 4;
    std::vector<Uint8> a((size_t)w * h), one((size_t)w * h); float x = pad + lean * (h - base); const auto l = letters(s);
    for (size_t i = 0; i < l.size(); ++i) {
        int x0, y0, x1, y1, adv, lsb; const float sx = k * narrow(style); stbtt_GetCodepointHMetrics(&font, l[i], &adv, &lsb); const float part = x - std::floor(x);
        stbtt_GetCodepointBitmapBoxSubpixel(&font, l[i], sx, k, part, 0, &x0, &y0, &x1, &y1); const int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) { std::vector<Uint8> g((size_t)gw * gh); stbtt_MakeCodepointBitmapSubpixel(&font, g.data(), gw, gh, gw, sx, k, part, 0, l[i]);
            for (int r = 0; r < gh; ++r) { const int yy = base + y0 + r; if (yy < 0 || yy >= h) continue; const float at = std::floor(x) + x0 + lean * (base - yy); const int whole = (int)std::floor(at); const float rest = at - whole;
                for (int c = 0; c <= gw; ++c) { const float v = (c < gw ? g[(size_t)r * gw + c] * (1 - rest) : 0) + (c ? g[(size_t)r * gw + c - 1] * rest : 0); const int xx = whole + c; if (xx >= 0 && xx < w) { Uint8 &q = a[(size_t)yy * w + xx]; q = (Uint8)std::min(255.f, q + v); } } } }
        x += adv * sx + (style != kPlain ? px * .02f * narrow(style) : 0); if (i + 1 < l.size()) x += sx * stbtt_GetCodepointKernAdvance(&font, l[i], l[i + 1]);
    }
    if (fat > 0) a = thicker(a, w, h, fat); o.fill = texture(a, w, h); if (edge > 0) o.line = texture(thicker(a, w, h, edge), w, h);
    o.w = (float)w / Z; o.h = (float)h / Z; o.pad = (float)pad / Z; return words[key] = o;
}
// `y` is the middle of the line; align -1 left, 0 middle, 1 right
void say(const string &s, float x, float y, float size, SDL_Color c, Style style = kPlain, int align = -1, SDL_Color line = kInk) {
    if (s.empty() || !have_font) return; const Word &w = word(s, size, style); const float in = w.w - 2 * w.pad; const SDL_FRect r{std::round((x - w.pad - (align == 0 ? in / 2 : align > 0 ? in : 0)) * Z), std::round((y - w.h / 2) * Z), w.w * Z, w.h * Z};
    if (w.line) { SDL_SetTextureColorMod(w.line, line.r, line.g, line.b); SDL_RenderCopyF(ren, w.line, nullptr, &r); }
    SDL_SetTextureColorMod(w.fill, c.r, c.g, c.b); SDL_SetTextureAlphaMod(w.fill, c.a); SDL_RenderCopyF(ren, w.fill, nullptr, &r);
}
string shorten(const string &s, float size, Style st, float most) { if (width(s, size, st) <= most) return s; string t = s; while (t.size() > 4 && width("..." + t, size, st) > most) { t.erase(0, 1); while (!t.empty() && ((unsigned char)t[0] >> 6) == 2) t.erase(0, 1); } return "..." + t; }
std::vector<string> wrap(const string &s, float size, Style style, float most) {
    std::vector<string> r; string l, w; std::istringstream i(s);
    while (i >> w) { const string t = l.empty() ? w : l + " " + w; if (!l.empty() && width(t, size, style) > most) { r.push_back(l); l = w; } else l = t; } if (!l.empty()) r.push_back(l); return r;
}
float paragraph(const string &s, float x, float y, float size, Style style, float most, SDL_Color c = kWhite) { for (auto &l : wrap(s, size, style, most)) { say(l, x, y + size * .7f, size, c, style); y += size * 1.35f; } return y; }

// ---- things to press ----

struct Spot { string id; Box b; };
std::vector<Spot> spots, last_spots; string focus, press_id, over_id; P mouse{-1, -1}; bool clicked = false, chosen = false, by_mouse = false;
int layer = 0, top_layer = 0;   // a question on top takes everything
bool hot(const string &id, Box b) {
    if (layer != top_layer) return false; spots.push_back({id, b}); if (by_mouse && b.in(mouse)) over_id = id;
    if ((clicked && b.in(mouse)) || (chosen && focus == id)) { clicked = chosen = false; focus = id; return true; } return false;
}
bool lit(const string &id) { return layer == top_layer && (by_mouse ? over_id == id : focus == id); }
void ring(Box b, float r) { if (motion || !by_mouse) framed({b.x - 4, b.y - 4, b.w + 8, b.h + 8}, r + 4, 3, kWhite, rgb(0x1f8bff), rgb(0x1f8bff)); }
bool plaque(const string &id, const string &text, Box b, bool able = true, float size = 15.5f) {
    const bool on = able && lit(id); if (on) ring(b, b.h / 2); framed(b, b.h / 2, 2.5f, rgb(0x24092e), able ? (on ? rgb(0xffee9a) : kGold1) : rgb(0xb9a884), able ? kGold2 : rgb(0x8d7a58));
    say(shorten(text, size, kBold, b.w - 24), b.x + b.w / 2, b.y + b.h / 2, size, rgb(0x2a1010, able ? 255 : 150), kBold, 0); return able && hot(id, b);
}
struct Row { float x, y; Box next(const string &t) { const Box b{x, y, width(t, 15.5f, kBold) + 38, 36}; x += b.w + 12; return b; } };

// ---- what is going on ----

string page = "PLAY", help = "Start Super Dragon Ball Z at its original speed."; Env own; int slot_shown = 1; string online_kind;
pid_t game = 0, setup = 0, server = 0; int setup_from = -1; string setup_rest, setup_iso; std::ofstream setup_log; Progress step; bool stopping = false, setup_stopped = false, warned = false, was_online = false, leaving = false;
std::atomic<int> painting{0}; string paint_bad; std::thread painter; std::function<void(string)> painted;
string *typing = nullptr; string typing_name; int typing_most = 0; bool typing_upper = false;
struct Question { string text; std::vector<std::pair<string, std::function<void()>>> answers; }; std::unique_ptr<Question> question;
struct Files { string title, ending, at; std::vector<std::pair<string, bool>> list; int from = 0; std::function<void(string)> done; }; std::unique_ptr<Files> files;

string mine(const string &k, const string &otherwise) { auto f = own.find(k); return f != own.end() && !f->second.empty() ? f->second : otherwise; }
void keep() { string t; for (auto &k : own) t += k.first + "=" + k.second + "\n"; write(own_file(), t); }
void open(const string &p) { page = p; typing = nullptr; SDL_StopTextInput(); }
void ask(const string &text, const string &yes, std::function<void()> f) { question.reset(new Question{text, {{"No", [] {}}, {yes, std::move(f)}}}); focus = "answer0"; }
bool running(const string &name) { std::error_code e; for (auto &d : fs::directory_iterator("/proc", e)) { const string n = d.path().filename().string(); if (std::isdigit((unsigned char)n[0]) && trim(read(d.path().string() + "/comm")) == name) return true; } return false; }

void list_files() {
    files->list.clear(); files->from = 0; std::error_code e; std::vector<string> dirs, fit;
    for (auto it = fs::directory_iterator(files->at, fs::directory_options::skip_permission_denied, e); !e && it != fs::directory_iterator(); it.increment(e)) {
        const string n = it->path().filename().string(); if (n.empty() || n[0] == '.') continue; std::error_code x; if (it->is_directory(x)) { dirs.push_back(n); continue; }
        string end = it->path().extension().string(); for (char &c : end) c = (char)std::tolower((unsigned char)c); if (end == files->ending) fit.push_back(n);
    }
    auto less = [](const string &a, const string &b) { return strcasecmp(a.c_str(), b.c_str()) < 0; }; std::sort(dirs.begin(), dirs.end(), less); std::sort(fit.begin(), fit.end(), less);
    for (auto &n : fit) files->list.push_back({n, false}); for (auto &n : dirs) files->list.push_back({n, true}); focus = files->list.empty() ? "up" : "file0";
}
void choose(const string &title, const string &ending, std::function<void(string)> done) {
    string at = fs::path(mine("folder", "")).string(); const string home = env("HOME"); std::error_code e;
    if (at.empty() || !fs::is_directory(at, e)) at = fs::is_directory(home + "/Downloads", e) ? home + "/Downloads" : home.empty() ? "/" : home;
    files.reset(new Files{title, ending, at, {}, 0, std::move(done)}); list_files();
}

void paint(const string &iso, std::function<void(string)> then) { if (painting) return; painting = 1; painted = std::move(then); if (painter.joinable()) painter.join(); painter = std::thread([iso] { paint_bad = art::make(iso); painting = 2; }); }

void done_installing(bool good, const string &more) {
    open(good ? "PLAY" : "INSTALL"); if (good) focus = "start";
    help = good ? "Installed. Press START and have a good fight!" + more : setup_stopped ? "Installing was stopped. You can start it again; finished parts are kept." : "Installing did not work: " + step.last.substr(0, 110) + "  Details: " + install_log();
}
void install(const string &iso) {
    if (setup) return; if (game) { help = "Close the game first."; return; }
    string bad = wrong(iso); if (bad.empty()) bad = hindrance(); if (!bad.empty()) { help = bad; return; }
    ensure(); setup_log = std::ofstream(install_log()); step = Progress(); setup_stopped = false; setup_rest.clear(); unfinished();
    setup = launch(builder(iso), builder_environment(), "", &setup_from, true); if (setup < 0) { setup = 0; help = "The installer did not start."; return; }
    fcntl(setup_from, F_SETFL, O_NONBLOCK); setup_iso = iso; open("INSTALL"); focus = "cancel"; help = "Installing. You can leave this window in the background.";
}
void choose_disc() { choose("Choose your own Super Dragon Ball Z disc image (US)", ".iso", [](string f) { install(f); }); }

string asked; int tries = 0; double again = 0;
// Steam says no while it is still signing in: worth another try. The reasons are kept, since every try writes a new log.
bool steam_not_ready(const string &why) { for (const char *t : {"Steam is offline", "Steam did not start", "Steam could not open", "Steam does not offer"}) if (starts(why, t)) return true; return false; }
void remember(const string &why) { char t[40]; const std::time_t n = std::time(nullptr); std::strftime(t, sizeof t, "%Y-%m-%d %H:%M:%S  ", std::localtime(&n)); std::ofstream o(fs::path(game_log()).parent_path() / "online_tries.log", std::ios::app); o << t << why << "\n"; }
void start_game(const string &match);
void play(const string &match) { tries = 0; again = 0; asked = match; start_game(match); }
void start_game(const string &match) {
    if (game) { help = "The game is already open."; return; }
    if (setup || !installed()) { open("INSTALL"); focus = "disc"; return; }
    if (painting) { help = "One moment, the launcher's pictures are being made..."; return; }
    const string iso = mine("iso", ""); if (!exists(iso)) { choose("Choose your Super Dragon Ball Z disc image", ".iso", [match](string f) { const string bad = wrong(f); if (!bad.empty()) { help = bad; return; } own["iso"] = f; keep(); play(match); }); return; }
    ensure(); Env m = game_environment(); was_online = !match.empty(); if (was_online) { m["PS2_ONLINE"] = match; m["PS2_ONLINE_DELAY"] = mine("delay", "2"); }
    std::error_code e; fs::remove(game_log(), e); game = launch(game_line(iso), environment(m, false), game_log(), nullptr, true);   // lives on when this window is closed
    if (game < 0) { game = 0; help = "The game did not start."; return; }
    stopping = warned = false; open("PLAY"); help = was_online ? "Connecting..." : "Starting the game...";
}
string after(const string &log, const string &what) { const size_t a = log.rfind(what); if (a == string::npos) return ""; const size_t b = log.find('\n', a); return trim(log.substr(a + what.size(), b == string::npos ? string::npos : b - a - what.size())); }
string online_state(const string &log) {
    const string s = after(log, "[online] step "); int n, ms; char how[32] = "";
    if (std::sscanf(s.c_str(), "%d, ping %d ms, %31[a-z]", &n, &ms, how) == 3) return "Online match running. Delay to the other player: " + std::to_string(ms) + " ms" + (!strcmp(how, "server") ? ", through the server." : !strcmp(how, "steam") ? ", through Steam." : ".");
    if (log.find("backend ready") != string::npos) return "The match is starting. Both players choose together from the title screen.";
    if (log.find("connected as player") != string::npos) return "Found the other player. You are player " + after(log, "connected as player").substr(0, 1) + ".";
    if (log.find("waiting for the other player") != string::npos) return "Waiting for the other player. They need the same room code.";
    return log.find("asking Steam") != string::npos ? "Connecting to Steam..." : "Looking for the server...";
}
void watch() {
    int s;
    if (server && waitpid(server, &s, WNOHANG) == server) server = 0;
    if (painting == 2) { painter.join(); painting = 0; load_pictures(); auto f = std::move(painted); if (f) f(paint_bad); }
    if (setup) {
        char b[4096]; ssize_t n; while ((n = ::read(setup_from, b, sizeof b)) > 0) setup_rest.append(b, n);
        for (size_t at; (at = setup_rest.find('\n')) != string::npos; setup_rest.erase(0, at + 1)) { const string l = setup_rest.substr(0, at); setup_log << l << std::endl; step.says(l); }
        if (waitpid(setup, &s, WNOHANG) == setup) {
            const string iso = setup_iso; const bool good = code_of(s) == 0 && installed() && !setup_stopped; close(setup_from); setup_log.close();
            if (good) { own["iso"] = iso; own["folder"] = fs::path(iso).parent_path().string(); keep(); finished(iso); }
            setup = 0;
            if (good && !art::complete()) { step.part = .99; step.text = "Making the launcher's pictures from your game..."; paint(iso, [](string bad) { done_installing(true, bad.empty() ? "" : " (The launcher's pictures could not be made: " + bad + ".)"); }); }
            else done_installing(good, "");
        }
    }
    if (again > 0 && now_s > again) { again = 0; if (!game && page == "PLAY") start_game(asked); }
    if (!game) return; const string log = read(game_log());
    if (waitpid(game, &s, WNOHANG) != game) {
        if (!warned && log.find("using software GS") != string::npos) { warned = true; help = "The fast graphics did not start, so battles will be slow. Is a Vulkan driver installed for your graphics card?"; }
        else if (!warned && page == "PLAY") help = was_online ? online_state(log) : log.find("backend ready") != string::npos ? "Playing. Have a good fight!" : "Starting the game...";
        return;
    }
    game = 0; string why = after(log, "halted: "); const string failed = after(log, "[online] failed: ");
    if (was_online && !stopping && (!failed.empty() || starts(why, "online: "))) {
        const string reason = failed.empty() ? why.substr(8) : failed; remember(reason);
        if (steam_not_ready(failed) && ++tries < 6) { help = "Steam is not ready yet. Trying again... (" + std::to_string(tries) + " of 5)"; again = now_s + 3; return; }
        open("ONLINE"); help = "The match ended: " + reason + "."; return;
    }
    help = stopping ? "The game was stopped." : why == "window closed" ? "Welcome back. Press START to play again." : "The game stopped by itself" + (why.empty() ? "" : ": " + why) + ". Details: " + game_log();
}

// ---- pages ----

constexpr float X = 510, R = 1029, WIDE = R - X;
void type(string *to, const string &name, int most, bool upper) { typing = to; typing_name = name; typing_most = most; typing_upper = upper; if (!by_mouse) focus = "key0"; SDL_StartTextInput(); }
void typed(const string &t) { if (!typing) return; for (char c : t) if ((int)typing->size() < typing_most && (std::isalnum((unsigned char)c) || (!typing_upper && strchr(".:-", c)))) *typing += typing_upper ? (char)std::toupper((unsigned char)c) : c; keep(); }

void field(const string &id, const string &label, string *value, int most, bool upper, float y) {
    say(label, X, y, 17, kWhite, kBold); const Box b{735, y - 17, 294, 34}; if (lit(id) || typing == value) ring(b, 3); framed(b, 3, 2, rgb(0x5a2f16), kCream, kCream);
    say(shorten(*value, 17, kBold, b.w - 24) + (typing == value && (int)(now_s * 2) % 2 == 0 ? "|" : ""), b.x + 10, y, 17, kBrown, kBold); if (hot(id, b)) type(value, label, most, upper);
}
struct Choice { const char *label, *help, *key; std::vector<const char *> values, names; const char *otherwise; };
void row(const Choice &c, float y) {
    say(c.label, X, y, 17, kWhite, kBold); const string v = get(ini(), c.key, c.otherwise); size_t at = 0; for (size_t k = 0; k < c.values.size(); ++k) if (!strcasecmp(c.values[k], v.c_str())) at = k;
    const string id = c.key; const Box b{735, y - 18, 294, 36}, l{735, y - 18, 40, 36}, r{989, y - 18, 40, 36}; const bool on = lit(id) || lit(id + "<"); if (on) { ring(b, 5); help = c.help; }
    framed(b, 5, 2, rgb(0xffb020), rgb(0x1b1440), rgb(0x0e0a24)); shape({{l.x + 26, y - 11}, {l.x + 11, y}, {l.x + 26, y + 11}}, kGold1, kGold2); shape({{r.x + 14, y - 11}, {r.x + 29, y}, {r.x + 14, y + 11}}, kGold1, kGold2);
    say(c.names[at], b.x + b.w / 2, y, 15.5f, kWhite, kBold, 0);
    int by = 0; if (by_mouse && hot(id + "<", l)) by = -1; else if (hot(id, by_mouse ? Box{775, y - 18, 254, 36} : b)) by = 1;
    if (by) { set(ini(), c.key, c.values[(at + by + c.values.size()) % c.values.size()]); help = string(c.help) + (game ? " It counts from the next start." : ""); }
}
const std::vector<Choice> kChoices{
    {"Screen", "Play in a window or fill the screen.", "screen_mode", {"Windowed", "Borderless", "Fullscreen"}, {"Window", "Borderless full screen", "Full screen"}, "Windowed"},
    {"Window size", "How big the picture is. Larger sizes are also sharper.", "resolution", {"960x720", "1280x720", "1280x800", "1600x900", "1920x1080", "2560x1440"}, {"960 x 720", "1280 x 720", "1280 x 800 (Steam Deck)", "1600 x 900", "1920 x 1080", "2560 x 1440"}, "1280x720"},
    {"Picture shape", "4:3 is the original shape. 8:7 shows the PS2 picture without stretching it. 16:9 shows more at the sides; online, only when both of you choose it.", "aspect", {"4:3", "8:7", "16:9"}, {"4:3 (original)", "8:7", "16:9 (wide)"}, "4:3"},
    {"Texture detail", "Keeps floors and walls clear at an angle.", "aniso", {"Off", "4x", "16x"}, {"Original", "Sharper (4x)", "Sharpest (16x)"}, "Off"},
    {"Smooth display", "V-Sync stops the picture from tearing.", "vsync", {"On", "Off"}, {"On", "Off"}, "On"}};
void settings_page() {
    float y = 172; for (auto &c : kChoices) { row(c, y); y += 52; }
    if (plaque("again", "Install from a disc image...", {X, y - 4, 250, 36})) { open("INSTALL"); focus = "disc"; }
}

// Each player brings their own card to a match: say so when it holds nothing, once.
bool told_empty = false;
bool no_save() { return read(card(1)).find("BASLUS-21442") == string::npos; }
bool has_steam() { return exists(root + "/build/native-sdbz/libsteam_api.so"); }
void online_page() {
    const bool steam = mine("route", has_steam() ? "steam" : "server") == "steam"; string &room = own["room"], &to = own["server"]; float y = 172;
    say("Connect through", X, y, 17, kWhite, kBold); if (plaque("way", steam ? "Steam" : "My own server", {735, y - 18, 294, 36})) { own["route"] = steam ? "server" : "steam"; keep(); help = steam ? "For a server you or a friend runs." : "Both of you need Steam open, each with your own account."; }
    y += 50; if (!steam) { field("server", "Server", &to, 80, false, y); y += 50; } field("room", "Room code", &room, 12, true, y); y += 50;
    static const char *names[] = {"1 - quickest", "2 - normal", "3 - far away", "4 - very far away"}; const string d = mine("delay", "2"); const int at = d.size() == 1 && d[0] >= '1' && d[0] <= '4' ? d[0] - '1' : 1;
    say("Button delay", X, y, 17, kWhite, kBold); if (plaque("delay", names[at], {735, y - 18, 294, 36})) { own["delay"] = std::to_string((at + 1) % 4 + 1); keep(); help = "Higher feels a little slower but jumps less with a far away friend. Player 1's choice counts."; }
    y += 40; Row r{X, y};
    if (plaque("fight", "Fight!", r.next("Fight!"))) {
        const bool good_room = room.size() >= 3 && room.size() <= 12, good_to = !to.empty() && to[0] != ':';
        if (!steam && !good_to) help = "Fill in the server's address first, for example 203.0.113.5"; else if (!good_room) help = "Choose a room code of 3 to 12 letters or numbers, the same one for both of you.";
        else if (steam && !has_steam()) help = "This build has no Steam in it. Unpack the whole download again and install once more.";
        else if (steam && !running("steam")) help = "Open Steam and sign in first, then press Fight! again.";
        else if (!told_empty && no_save()) { told_empty = true; help = "Your memory card has no Super Dragon Ball Z save on it, so your friend will not see your fighters. Import yours under SAVES, or press Fight! again to play without."; }
        else { keep(); play(steam ? "steam=1;room=" + room : "server=" + (to.find(':') != string::npos ? to : to + ":47743") + ";room=" + room); }
    }
    if (plaque("code", "New code", r.next("New code"))) { std::random_device q; room.clear(); for (int k = 0; k < 6; ++k) room += "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"[q() % 32]; keep(); help = "Give this code to your friend."; }
    const string host = server ? "Stop my server" : "Run a server here";
    if (!steam && plaque("host", host, r.next(host))) {
        const string f = root + "/server/deploy/sdbz-server-x86_64"; if (server) { stop_group(server); int s; waitpid(server, &s, 0); server = 0; help = "Your server has stopped."; }
        else if (access(f.c_str(), X_OK)) help = "The server program is missing: server/deploy/sdbz-server-x86_64";
        else { server = launch({f, "47743"}, environment({}, true), "", nullptr, true); if (server < 0) server = 0; if (to.empty()) to = "127.0.0.1"; keep(); help = "Your server runs while this window is open. Friends outside your home need UDP port 47743 opened in your router."; }
    }
    paragraph((steam ? string("You both type the same room code. Steam will show you as playing Spacewar, its test game. ") : string()) + "Your own card is slot 1 if you are player 1, slot 2 if you are player 2. Only your own card is saved on this PC, and it is backed up before every match.", X, y + 50, 15, kPlain, WIDE);
}

void controls_page() {
    static const char *rows[][2] = {{"Cross (confirm)", "Z"}, {"Circle", "X"}, {"Square", "A"}, {"Triangle", "S"}, {"L1 / R1", "Q / W"}, {"L2 / R2", "1 / 2"}, {"Move", "Arrow keys"}, {"Start", "Enter"}, {"Select", "Backspace"}};
    for (int k = 0; k < 9; ++k) { const float x = X + (k / 5) * 268.f, y = 174 + (k % 5) * 48.f; say(rows[k][0], x, y, 17, kWhite, kBold); const float w = std::max(54.f, width(rows[k][1], 15, kBold) + 26); const Box b{x + 250 - w, y - 18, w, 36}; round(b, 6, rgb(0x5a2f16), rgb(0x5a2f16)); round({b.x + 2, b.y + 2, b.w - 4, b.h - 7}, 5, kCream, kCream); say(rows[k][1], b.x + w / 2, y - 1, 15, kBrown, kBold, 0); }
    paragraph("Controllers work too, the Steam Deck's own buttons as well: plug one in before you start the game.", X, 418, 15, kPlain, WIDE);
}

string stamp_of(const string &f, const char *how) { struct stat s; if (stat(f.c_str(), &s)) return ""; char t[64]; std::strftime(t, sizeof t, how, std::localtime(&s.st_mtime)); return t; }
bool copy_card(const string &prefix) { std::error_code e; fs::create_directories(backups(), e); char t[64]; const std::time_t n = std::time(nullptr); std::strftime(t, sizeof t, "%Y-%m-%d %H.%M.%S", std::localtime(&n)); return fs::copy_file(card(slot_shown), backups() + "/" + prefix + "Slot " + std::to_string(slot_shown) + " " + t + ".ps2", e) && !e; }
void replace_card(const string &from, const string &what) {
    std::error_code e; if (game) { help = "Close the game first: it is using the memory card."; return; }
    if ((long)fs::file_size(from, e) != kCardBytes) { help = "That file is not an 8 MB memory card image, so nothing was changed."; return; }
    ask("Use " + what + " as the memory card in slot " + std::to_string(slot_shown) + "? The one you have now is backed up first.", "Yes", [from] {
        std::error_code x; ensure(); if (exists(card(slot_shown)) && !copy_card("Before change ")) { help = "The backup did not work, so nothing was changed."; return; }
        const string to = card(slot_shown), part = to + ".part"; if (fs::copy_file(from, part, fs::copy_options::overwrite_existing, x) && !x) { fs::rename(part, to, x); } help = x ? "That did not work: " + x.message() : "Done. Your old memory card is in the backups."; });
}
void saves_page() {
    Row r{X, 152}; for (int k = 1; k < 3; ++k) { const string t = "Slot " + std::to_string(k) + "  -  Player " + std::to_string(k); const Box b = r.next(t); if (plaque("slot" + std::to_string(k), t, b)) slot_shown = k; if (slot_shown != k) round(b, 18, rgb(0x4a0e63, 130), rgb(0x4a0e63, 130)); }
    static string looked; static bool used; const string c = card(slot_shown), when = stamp_of(c, "%-d %B %Y, %H:%M"); if (looked != c + when) { looked = c + when; used = read(c).find("BASLUS-21442") != string::npos; }
    say(used ? "This card has a Super Dragon Ball Z save." : !when.empty() ? "This card has no Super Dragon Ball Z save yet." : "No card here yet. The game makes one when it starts.", X, 214, 17, kWhite, kBold);
    say(when.empty() ? "To save in the game: OPTIONS, then Save/Load." : "Last written " + when, X, 238, 15, kWhite);
    Row b{X, 262}; if (plaque("backup", "Back up now", b.next("Back up now"), !when.empty())) help = copy_card("") ? "The card in slot " + std::to_string(slot_shown) + " is backed up." : "The backup did not work.";
    if (plaque("import", "Import a card...", b.next("Import a card..."))) choose("Choose an 8 MB PlayStation 2 memory card", ".ps2", [](string f) { replace_card(f, "this card"); });
    if (plaque("folder", "Open folder", b.next("Open folder"))) { std::error_code e; fs::create_directories(backups(), e); const pid_t id = launch({"sh", "-c", "xdg-open \"$0\" >/dev/null 2>&1 &", backups()}, environment({}, true), "", nullptr, true); int s; if (id > 0) waitpid(id, &s, 0); help = "The backups are in " + backups(); }
    say("Backups", X, 326, 17, kWhite, kBold); std::error_code e; std::vector<fs::path> all; for (auto &f : fs::directory_iterator(backups(), e)) if (f.path().extension() == ".ps2") all.push_back(f.path());
    std::sort(all.begin(), all.end(), [](const fs::path &a, const fs::path &b) { std::error_code x; return fs::last_write_time(a, x) > fs::last_write_time(b, x); }); if (all.empty()) say("No backups yet.", X, 354, 15, kWhite);
    for (size_t k = 0; k < std::min<size_t>(3, all.size()); ++k) { const float y = 358 + k * 42.f; say(shorten(all[k].stem().string(), 15, kPlain, 380), X, y, 15, kWhite); if (plaque("back" + std::to_string(k), "Bring back", {R - 116, y - 16, 116, 32}, true, 13)) replace_card(all[k].string(), "this backup"); }
}

void install_page() {
    float y = paragraph(installed() && !setup ? "The game is installed. Install again after an update, or if it no longer starts." : "The game is made on your PC, from your own disc image.", X, 144, 17, kBold, WIDE);
    y = paragraph("You need the US version (SLUS-21442) as an .iso file. It takes about 5 to 30 minutes and 4 GB of space, and your PC will be busy meanwhile. Your saves are kept.", X, y + 8, 15, kPlain, WIDE) + 16;
    const bool busy = setup || painting; Row r{X, y}; if (plaque("disc", "Choose disc image...", r.next("Choose disc image..."), !busy)) choose_disc();
    if (setup && plaque("cancel", "Cancel", r.next("Cancel"))) ask("Stop installing?", "Stop", [] { if (setup) { setup_stopped = true; stop_group(setup); } });
    if (busy) { const Box b{X, y + 62, WIDE, 26}; framed(b, 5, 2, rgb(0x5a2f16), kCream, kCream); round({b.x + 4, b.y + 4, std::max(8.f, (float)((b.w - 8) * step.part)), b.h - 8}, 3, kGold1, kGold2); say(step.text + "  " + std::to_string((int)(step.part * 100)) + " %", X, y + 108, 15, kWhite, kBold); }
}

// ---- on top: questions, files, keys ----

void panel(Box b) {
    round({b.x - 4, b.y - 4, b.w + 8, b.h + 8}, 2, kInk, kInk); round(b, 2, kRed, kRed); round({b.x + 10, b.y + 10, b.w - 20, b.h - 20}, 2, kInk, kInk); round({b.x + 12, b.y + 12, b.w - 24, b.h - 24}, 2, rgb(0x651487), rgb(0x3f0b57));
    rect({b.x + 60, b.y + 20, b.w - 120, 2}, rgb(0xffb020)); rect({b.x + 60, b.y + b.h - 22, b.w - 120, 2}, rgb(0xffb020)); rect({b.x + 20, b.y + 60, 2, b.h - 120}, rgb(0xffb020)); rect({b.x + b.w - 22, b.y + 60, 2, b.h - 120}, rgb(0xffb020));
    for (int k = 0; k < 4; ++k) { const float x = k % 2 ? b.x + b.w - 46 : b.x - 10, y = k / 2 ? b.y + b.h - 46 : b.y - 10; rect({x - 2, y - 2, 60, 60}, kInk); rect({x, y, 56, 56}, kRed); rect({x + 8, y + 8, 40, 40}, kInk); rect({x + 10, y + 10, 36, 36}, kRed); rect({x + 16, y + 16, 24, 24}, kInk); rect({x + 18, y + 18, 20, 20}, rgb(0x42104f)); }
}
void shade() { rect({0, 0, W, H}, rgb(0x050010, 170)); }
void question_box() {
    shade(); panel({300, 200, 520, 240}); float y = 250; for (auto &l : wrap(question->text, 18, kBold, 420)) { say(l, 560, y, 18, kWhite, kBold, 0); y += 26; }
    const size_t n = question->answers.size(); for (size_t k = 0; k < n; ++k) if (plaque("answer" + std::to_string(k), question->answers[k].first, {560 - n * 80.f + k * 160 + 10, 372, 140, 38})) { auto f = question->answers[k].second; question.reset(); focus.clear(); f(); return; }
}
void files_box() {
    shade(); panel({150, 50, 820, 556}); say(files->title, 200, 102, 19, kWhite, kBold); say(shorten(files->at, 14, kPlain, 700), 200, 128, 14, rgb(0xffe08a));
    auto go = [](const string &to) { files->at = to; own["folder"] = to; list_files(); }; string to; Row r{200, 146};
    if (plaque("up", "Folder up", r.next("Folder up"))) to = fs::path(files->at).parent_path().string(); if (plaque("home", "Home", r.next("Home"))) to = env("HOME");
    const string user = env("USER"), media = exists("/run/media/" + user) ? "/run/media/" + user : exists("/run/media") ? "/run/media" : exists("/media/" + user) ? "/media/" + user : "/media"; if (plaque("media", "Cards and drives", r.next("Cards and drives"))) to = media;
    if (plaque("close", "Cancel", {820, 146, 100, 36})) { files.reset(); focus.clear(); return; }
    if (!to.empty()) { go(to); return; }
    const int shown = 9, n = (int)files->list.size(); for (int k = 0; k < n; ++k) if (focus == "file" + std::to_string(k) && !by_mouse) files->from = std::clamp(files->from, std::max(0, k - shown + 1), k); files->from = std::clamp(files->from, 0, std::max(0, n - shown));
    if (!n) say(string("No ") + files->ending + " files or folders here.", 200, 214, 16, kWhite);
    for (int k = files->from; k < std::min(n, files->from + shown); ++k) {
        const auto f = files->list[k]; const string id = "file" + std::to_string(k); const Box b{196, 196 + (k - files->from) * 40.f, 700, 36}; const bool on = lit(id); round(b, 6, on ? kGold1 : rgb(0x1b1440, 170), on ? kGold2 : rgb(0x1b1440, 170));
        const float y = b.y + 18; if (f.second) { round({b.x + 12, y - 9, 10, 6}, 2, rgb(0xffb020), rgb(0xffb020)); round({b.x + 12, y - 6, 22, 15}, 2, kGold1, kGold2); } else ball(b.x + 23, y, 24, 4);
        say(shorten(f.first, 15.5f, kBold, 620), b.x + 46, y, 15.5f, on ? kBrown : kWhite, kBold); if (hot(id, b)) { const string whole = (fs::path(files->at) / f.first).string(); if (f.second) { go(whole); return; } auto done = files->done; own["folder"] = files->at; keep(); files.reset(); focus.clear(); done(whole); return; }
    }
    if (n > shown) { const float h = 356.f * shown / n; round({904, 196 + 356.f * files->from / n, 8, h}, 4, kGold1, kGold2); }
    // for controllers: the row under the last one that is shown
    if (!by_mouse && files->from + shown < n) spots.push_back({"file" + std::to_string(files->from + shown), {196, 196 + shown * 40.f, 700, 36}});
    if (!by_mouse && files->from > 0) spots.push_back({"file" + std::to_string(files->from - 1), {196, 188, 700, 8}});
}
void keys_box() {
    shade(); panel({230, 110, 660, 436}); say(typing_name, 280, 162, 19, kWhite, kBold); framed({280, 180, 560, 40}, 3, 2, rgb(0x5a2f16), kCream, kCream); say(shorten(*typing, 20, kBold, 520) + ((int)(now_s * 2) % 2 ? "" : "|"), 292, 200, 20, kBrown, kBold);
    const string keys = typing_upper ? "1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ" : "1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ.:-"; string put;
    for (size_t k = 0; k < keys.size(); ++k) { const string c(1, typing_upper ? keys[k] : (char)std::tolower((unsigned char)keys[k])); if (plaque("key" + std::to_string(k), c, {280 + (k % 10) * 56.f, 236 + (k / 10) * 50.f, 50, 42}, true, 18)) put = c; }
    if (!put.empty()) typed(put); if (plaque("erase", "Erase", {280, 452, 150, 40}) && !typing->empty()) { typing->pop_back(); keep(); }
    if (plaque("ok", "Done", {690, 452, 150, 40})) { keep(); typing = nullptr; SDL_StopTextInput(); focus = "fight"; }
}

// ---- the whole picture ----

struct Ember { float x, w, size, seconds, at, top; bool white; }; std::vector<Ember> embers; float unroll = 1, turn = 0; string shown_page;
struct Item { const char *name, *help; }; const Item kMenu[] = {{"PLAY", "Start Super Dragon Ball Z at its original speed."}, {"ONLINE", "Fight a friend over the internet, each with your own memory card."}, {"SETTINGS", "Screen, picture and smoothness."}, {"CONTROLS", "The keys on your keyboard. Controllers work too."}, {"SAVES", "Your two memory cards and their backups."}};

void draw(float dt) {
    SDL_SetRenderTarget(ren, stage); SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); spots.clear(); over_id.clear(); layer = 0; top_layer = question ? 3 : files ? 2 : typing && (!by_mouse || starts(focus, "key")) ? 1 : 0;
    if (pics[0].t) picture(pics[0], {0, 0, W, H}); else { shape({{0, 0}, {W, 0}, {W, H}, {0, H}}, rgb(0x050018), rgb(0x1a2a8c)); std::mt19937 q(7); for (int k = 0; k < 90; ++k) disc(q() % W, q() % H, .6f + q() % 10 / 8.f, rgb(0xffffff, 170), rgb(0xffffff, 170)); ball(880, 300, 420, 4); }
    { SDL_Vertex v[4] = {{{0, 0}, {0, 0, 10, 170}, {}}, {{560 * Z, 0}, {0, 0, 10, 0}, {}}, {{560 * Z, H * Z}, {0, 0, 10, 0}, {}}, {{0, H * Z}, {0, 0, 10, 170}, {}}}; const int i[6] = {0, 1, 2, 0, 2, 3}; SDL_RenderGeometry(ren, nullptr, v, 4, i, 6); }
    const bool home = page == "PLAY"; turn = motion ? std::clamp(turn + (home ? dt : -dt) * 3.4f, 0.f, 1.f) : home; const float h = 640; if (pics[1].t) picture(pics[1], {W + 6 - h * pics[1].w / pics[1].h, H + 34 - h, h * pics[1].w / pics[1].h, h}, (int)(255 * turn));
    if (motion) for (auto &e : embers) { const float t = std::fmod((float)now_s / e.seconds + e.at, 1.f); disc(e.x + e.w * t, H + (e.top - H) * t, e.size / 2, rgb(e.white ? 0xffffff : 0xffe85a, (int)(230 * std::min(t * 5, (1 - t) * 1.25f))), rgb(e.white ? 0xffffff : 0xffe85a, (int)(230 * std::min(t * 5, (1 - t) * 1.25f)))); }
    if (pics[2].t) picture(pics[2], {0, H - 142, W, 142}); else rect({0, H - 60, W, 60}, rgb(0xf0c040));
    if (pics[3].t) picture(pics[3], {100, 10, 198.f * pics[3].w / pics[3].h, 198}); else { say("SUPER", 60, 60, 40, kGold1, kTitle, -1, kRed); say("DRAGON BALL Z", 60, 125, 54, kGold1, kTitle, -1, kRed); }

    for (int k = 0; k < 5; ++k) {
        const Item &m = kMenu[k]; const string id = string("menu") + m.name; const bool here = page == m.name, on = lit(id); const float y = 243 + k * 62.f, x = here ? 74 : 64; const Box b{x, y - 19, 317, 38};
        framed(b, 19, 2.5f, on ? kWhite : kInk, here ? rgb(0xffdc50) : on ? rgb(0x9a34c0) : kPurple1, here ? kGold2 : kPurple2); ball(x, y, 54, k + 1); say(m.name, x + 45, y, 29, here ? rgb(0x1b5fe0) : kWhite, kTitle, -1, here ? kWhite : kInk);
        if (on && !game) help = m.help; if (hot(id, {x - 27, y - 27, 345, 54})) { if (here && home && !game && !by_mouse) play(""); else { open(m.name); help = m.help; } }
    }

    if (home) {
        if (!game) {
            const string t = installed() ? "START" : "INSTALL"; const bool on = lit("start"); const float g = motion ? .5f + .5f * sinf((float)now_s * 2.4f) : 1; for (int k = 5; k > 0; --k) { const float e = k * (2 + 3 * g); shape({{518 - e, 438 - e}, {783 + e, 432 - e}, {768 + e, 524 + e}, {499 - e, 530 + e}}, rgb(on ? 0xffffff : 0xffd040, 26), rgb(on ? 0xffffff : 0xffd040, 26)); }
            shape({{516, 437}, {786, 431}, {770, 527}, {496, 533}}, kInk, kInk); shape({{520, 441}, {781, 435}, {766, 523}, {501, 529}}, on ? rgb(0xfff0a0) : rgb(0xffe04a), kGold2); shape({{524, 445}, {777, 439}, {773, 462}, {520, 468}}, rgb(0xffffff, 110), rgb(0xffffff, 90));
            say(t, 641, 483, t.size() < 6 ? 46 : 38, rgb(0x1f6ff0), kTitle, 0, kWhite); if (hot("start", {499, 432, 284, 98})) play("");
        } else {
            framed({496, 432, 290, 100}, 12, 3, kInk, kPurple1, kPurple2); ball(540, 470 + (motion ? 5 * sinf((float)now_s * 7) : 0), 44, 4); say("PLAYING", 576, 468, 28, kWhite, kTitle); if (plaque("stop", "Stop the game", {560, 488, 190, 34})) ask("Stop the game now? Anything you have not saved is lost.", "Stop", [] { if (game) { stopping = true; stop_group(game); } });
        }
        if (painting) say("Making the launcher's pictures from your game...", 641, 410, 15, kWhite, kBold, 0);
    } else {
        if (shown_page != page) unroll = motion ? .08f : 1; unroll = std::min(1.f, unroll + dt * 4.5f); const float ph = 432 * unroll, py = 290 - ph / 2; if (unroll < 1 && ph < 130) framed({451, py, 628, ph}, 2, 10, kRed, kPurple1, kPurple2); else panel({451, py, 628, ph});
        if (unroll >= 1) { ball(945, 390, 170, 4, 34); say(page, X + 2, 116, 32, kGold1, kTitle); if (page == "ONLINE") online_page(); else if (page == "SETTINGS") settings_page(); else if (page == "CONTROLS") controls_page(); else if (page == "SAVES") saves_page(); else install_page(); }
    }
    shown_page = page;

    round({32, 570, 1060, 72}, 5, kInk, kInk); round({34, 572, 1056, 68}, 4, kRed, kRed); round({39, 577, 1046, 58}, 2, kPurple1, kPurple2); ball(71, 606, 34, 7); ball(1053, 606, 34, 7);
    auto l = wrap(help, 17, kBold, 920); if (l.size() < 2) say(help, 104, 606, 17, kWhite, kBold); else { l = wrap(help, 15, kBold, 920); for (size_t k = 0; k < std::min<size_t>(2, l.size()); ++k) say(k == 1 && l.size() > 2 ? l[k] + "..." : l[k], 104, 595 + k * 21.f, 15, kWhite, kBold); }
    // the box may go away while it is drawn, so what is drawn is what was there at the start
    const int now_top = top_layer; layer = now_top; if (now_top == 3 && question) question_box(); else if (now_top == 2 && files) files_box(); else if (now_top == 1 && typing) keys_box();
    last_spots = spots; clicked = chosen = false;

    SDL_SetRenderTarget(ren, nullptr); int ow, oh; SDL_GetRendererOutputSize(ren, &ow, &oh); const float s = std::min((float)ow / W, (float)oh / H); const SDL_FRect r{(ow - W * s) / 2, (oh - H * s) / 2, W * s, H * s};
    SDL_SetRenderDrawColor(ren, 5, 0, 24, 255); SDL_RenderClear(ren); SDL_RenderCopyF(ren, stage, nullptr, &r);
}
void move(int dx, int dy) {
    by_mouse = false; const Spot *from = nullptr; for (auto &s : last_spots) if (s.id == focus) from = &s; if (last_spots.empty()) return; if (!from) { for (auto &s : last_spots) if (s.id == "menu" + page || s.id == "start") { focus = s.id; if (s.id == "start") break; } if (std::none_of(last_spots.begin(), last_spots.end(), [](const Spot &s) { return s.id == focus; })) focus = last_spots[0].id; return; }
    const float x = from->b.x + from->b.w / 2, y = from->b.y + from->b.h / 2; float best = 1e9f; string to;
    for (auto &s : last_spots) { if (s.id == focus) continue; const float sx = s.b.x + s.b.w / 2, sy = s.b.y + s.b.h / 2, along = dx ? (sx - x) * dx : (sy - y) * dy; if (along < 6) continue;
        const float gap = dx ? std::max({0.f, s.b.y - from->b.y - from->b.h, from->b.y - s.b.y - s.b.h}) : std::max({0.f, s.b.x - from->b.x - from->b.w, from->b.x - s.b.x - s.b.w}), off = dx ? std::fabs(sy - y) : std::fabs(sx - x), v = along + gap * 4 + off * .25f; if (v < best) { best = v; to = s.id; } }
    if (!to.empty()) focus = to;
}
void back() { if (question) { question.reset(); focus.clear(); } else if (files) { files.reset(); focus.clear(); } else if (typing) { typing = nullptr; SDL_StopTextInput(); keep(); focus = "fight"; } else if (page != "PLAY") { open("PLAY"); focus = "menuPLAY"; help = kMenu[0].help; } }
P to_stage(int x, int y) { int ww, wh, ow, oh; SDL_GetWindowSize(window, &ww, &wh); SDL_GetRendererOutputSize(ren, &ow, &oh); const float px = x * (float)ow / ww, py = y * (float)oh / wh, s = std::min((float)ow / W, (float)oh / H); return {(px - (ow - W * s) / 2) / s, (py - (oh - H * s) / 2) / s}; }
void leave() { if (setup) ask("Stop installing and close?", "Close", [] { setup_stopped = true; stop_group(setup); leaving = true; }); else leaving = true; }

void event(const SDL_Event &e) {
    static Uint32 stick_at = 0; const bool away = game && !(SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS);   // the controller belongs to the game then
    switch (e.type) {
    case SDL_QUIT: leave(); break;
    case SDL_MOUSEMOTION: if (e.motion.xrel || e.motion.yrel) { mouse = to_stage(e.motion.x, e.motion.y); by_mouse = true; } break;
    case SDL_MOUSEBUTTONDOWN: if (e.button.button == SDL_BUTTON_LEFT) { mouse = to_stage(e.button.x, e.button.y); by_mouse = clicked = true; if (typing && top_layer == 0) { typing = nullptr; keep(); SDL_StopTextInput(); } } break;
    case SDL_MOUSEWHEEL: if (files) files->from -= e.wheel.y * 3; break;
    case SDL_DROPFILE: { const string f = e.drop.file; SDL_free(e.drop.file); if (!question && !files && !setup && !painting) install(f); break; }
    case SDL_TEXTINPUT: typed(e.text.text); break;
    case SDL_KEYDOWN: { const auto k = e.key.keysym; const bool in_field = typing && top_layer == 0;
        if (typing && k.sym == SDLK_BACKSPACE) { if (!typing->empty()) typing->pop_back(); keep(); } else if (typing && k.sym == SDLK_v && (k.mod & KMOD_CTRL)) { char *t = SDL_GetClipboardText(); if (t) typed(t); SDL_free(t); }
        else if (k.sym == SDLK_ESCAPE) back(); else if (in_field && (k.sym == SDLK_RETURN || k.sym == SDLK_KP_ENTER || k.sym == SDLK_TAB)) back();
        else if (k.sym == SDLK_UP) move(0, -1); else if (k.sym == SDLK_DOWN) move(0, 1); else if (k.sym == SDLK_LEFT) move(-1, 0); else if (k.sym == SDLK_RIGHT) move(1, 0);
        else if (k.sym == SDLK_RETURN || k.sym == SDLK_KP_ENTER || (k.sym == SDLK_SPACE && !typing)) { if (by_mouse && focus.empty()) move(0, 1); else chosen = true; by_mouse = false; } break; }
    case SDL_CONTROLLERDEVICEADDED: SDL_GameControllerOpen(e.cdevice.which); break;
    case SDL_CONTROLLERBUTTONDOWN: if (away) break; switch (e.cbutton.button) { case SDL_CONTROLLER_BUTTON_DPAD_UP: move(0, -1); break; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: move(0, 1); break; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: move(-1, 0); break; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: move(1, 0); break;
        case SDL_CONTROLLER_BUTTON_A: if (focus.empty() || by_mouse) { by_mouse = false; if (focus.empty()) { focus = page == "PLAY" ? "start" : ""; if (focus.empty()) move(0, 1); break; } } chosen = true; break; case SDL_CONTROLLER_BUTTON_START: if (page == "PLAY" && !question && !files && !game) play(""); break; case SDL_CONTROLLER_BUTTON_B: back(); break; } break;
    case SDL_CONTROLLERAXISMOTION: if (away || e.caxis.axis > SDL_CONTROLLER_AXIS_LEFTY) break; if (std::abs(e.caxis.value) < 9000) { stick_at = 0; break; } if (std::abs(e.caxis.value) > 20000 && (!stick_at || SDL_GetTicks() - stick_at > 260)) { stick_at = SDL_GetTicks(); const int v = e.caxis.value > 0 ? 1 : -1; e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX ? move(v, 0) : move(0, v); } break;
    }
}

int show(bool menu, const string &iso, const string &folder) {
    ensure(); for (const string &l : lines(read(own_file()))) { const size_t e = l.find('='); if (e != string::npos) own[trim(l.substr(0, e))] = trim(l.substr(e + 1)); }
    if (!iso.empty()) { own["iso"] = iso; keep(); }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"); SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0"); SDL_SetHint(SDL_HINT_APP_NAME, "Super Dragon Ball Z");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) { std::fprintf(stderr, "No window could be opened: %s\n", SDL_GetError()); return 1; }
    const bool deck = env("SteamDeck") == "1" || env("RECOMPLAUNCHER_MODE") == "bigpicture"; Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (folder.empty() ? 0 : SDL_WINDOW_HIDDEN) | (deck ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    window = SDL_CreateWindow("Super Dragon Ball Z", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, flags); if (window) { ren = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE); if (!ren) ren = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE | SDL_RENDERER_TARGETTEXTURE); }
    if (!ren) { std::fprintf(stderr, "No window could be opened: %s\n", SDL_GetError()); return 1; } SDL_SetWindowMinimumSize(window, W / 2, H / 2); SDL_StopTextInput();
    stage = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, W * Z, H * Z); SDL_SetTextureScaleMode(stage, SDL_ScaleModeLinear);
    font_data = read(root + "/build/native-sdbz/gsdx/resources/fonts/Roboto-Regular.ttf"); have_font = font_data.size() > 1000 && stbtt_InitFont(&font, (const unsigned char *)font_data.data(), 0); if (!have_font) std::fprintf(stderr, "The lettering is missing: build/native-sdbz/gsdx/resources/fonts. Unpack the whole download again.\n");
    load_pictures(); std::mt19937 q(std::random_device{}()); auto f = [&](float a, float b) { return a + (b - a) * (q() % 10000) / 10000.f; }; for (int k = 0; k < 34; ++k) embers.push_back({f(0, W), f(-90, 130), f(2, 6.5f), f(5, 12), f(0, 1), f(40, 300), q() % 3 == 0});
    if (!folder.empty()) {   // a picture of every page, for looking at without a screen
        motion = false; by_mouse = true; std::error_code e; fs::create_directories(folder, e); auto shot = [&](const string &n) { draw(0); SDL_SetRenderTarget(ren, nullptr); SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888); draw(0); if (!SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch)) SDL_SaveBMP(s, (folder + "/" + n + ".bmp").c_str()); SDL_FreeSurface(s); };
        for (auto &m : kMenu) { open(m.name); help = m.help; shot(m.name); } own["route"] = "server"; open("ONLINE"); shot("ONLINE-server"); open("INSTALL"); help = "The game is made on your PC."; shot("INSTALL"); step.part = .42; step.text = "Building the game: 140 of 338 parts."; setup = 1; shot("INSTALLING"); setup = 0;
        open("PLAY"); game = 1; shot("PLAYING"); game = 0; ask("Stop the game now? Anything you have not saved is lost.", "Stop", [] {}); shot("QUESTION"); question.reset(); own["folder"] = root; choose("Choose your own Super Dragon Ball Z disc image (US)", ".iso", [](string) {}); by_mouse = false; shot("FILES"); files.reset(); open("ONLINE"); string code = "GOKU42"; type(&code, "Room code", 12, true); shot("KEYS"); return 0;
    }
    if (menu) { open("ONLINE"); help = kMenu[1].help; focus = "room"; } else if (!installed()) help = "Welcome! First the game is made from your own disc image. Press INSTALL.";
    if (installed() && !art::complete() && exists(mine("iso", ""))) paint(mine("iso", ""), [](string bad) { help = bad.empty() ? kMenu[0].help : "The launcher's pictures could not be made: " + bad + ". It tries again next time."; });
    Uint64 last = SDL_GetPerformanceCounter(); double looked = -1;
    while (!leaving) {
        SDL_Event e; const bool idle = game || !(SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS); if (idle && SDL_WaitEventTimeout(&e, 100)) event(e); while (SDL_PollEvent(&e)) event(e);   // leaves the PC to the game
        const Uint64 n = SDL_GetPerformanceCounter(); const float dt = (float)(n - last) / SDL_GetPerformanceFrequency(); last = n; now_s += dt; if (now_s - looked > .4) { looked = now_s; watch(); }
        const Uint32 at = SDL_GetTicks(); draw(std::min(dt, .1f)); SDL_RenderPresent(ren); const Uint32 took = SDL_GetTicks() - at; if (took < 10) SDL_Delay(10 - took);
    }
    if (game && was_online && read(game_log()).find("both ready") == string::npos) stop_group(game);   // still looking for the other player: it has no window yet
    if (server) stop_group(server); if (painter.joinable()) painter.join(); SDL_Quit(); return 0;
}
}

int main(int count, char **list) {
    string iso, folder; bool menu = false, prepare_ = false, play_ = false, art_ = false;
    for (int k = 1; k < count; ++k) { const string a = list[k]; if (starts(a, "--game=")) iso = a.substr(7); else if (a == "--game" && k + 1 < count) iso = list[++k]; else if (a == "--pictures" && k + 1 < count) folder = list[++k]; else if (a == "--menu") menu = true; else if (a == "--prepare") prepare_ = true; else if (a == "--play") play_ = true; else if (a == "--art") art_ = true; }
    if (!iso.empty() && iso[0] != '/') { std::error_code e; iso = fs::absolute(iso, e).string(); }
    signal(SIGPIPE, SIG_IGN);
    if (art_) { const string bad = iso.empty() ? "which disc?" : art::make(iso); if (!bad.empty()) std::puts(bad.c_str()); return !bad.empty(); }   // only the pictures, for tests
    if (menu) return show(true, iso, folder);   // counts more than --play: it is a choice of the player
    if (prepare_) return prepare(iso);
    if (play_) return sdbz::play(iso);
    return show(false, "", folder);
}
