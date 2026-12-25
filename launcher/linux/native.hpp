// Where everything is, and the two things that also work without a window: setting the game up and starting it.
// The Linux twin of launcher/Native.cs; both keep the same files in the same places.
#pragma once
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

namespace sdbz {
namespace fs = std::filesystem;
using std::string;
using Env = std::map<string, string>;

inline string env(const char *n) { const char *v = std::getenv(n); return v ? v : ""; }
inline string trim(string s) { while (!s.empty() && std::isspace((unsigned char)s.back())) s.pop_back(); size_t i = 0; while (i < s.size() && std::isspace((unsigned char)s[i])) ++i; return s.substr(i); }
inline bool starts(const string &s, const string &p) { return s.compare(0, p.size(), p) == 0; }
inline string read(const string &f) { std::ifstream i(f, std::ios::binary); std::ostringstream o; o << i.rdbuf(); return o.str(); }
inline bool write(const string &f, const string &t) { std::ofstream o(f, std::ios::binary); o << t; o.close(); return !o.fail(); }
inline std::vector<string> lines(const string &t) { std::vector<string> r; std::istringstream i(t); string l; while (std::getline(i, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); r.push_back(l); } return r; }
inline bool exists(const string &f) { std::error_code e; return fs::exists(f, e); }

inline const string root = [] { std::error_code e; return fs::read_symlink("/proc/self/exe", e).parent_path().string(); }();
// RecompLauncher's folder for everything the game writes; without it things are where they always were
inline const string data = [] { string d = env("RECOMPLAUNCHER_DATA"); while (d.size() > 1 && d.back() == '/') d.pop_back(); return d; }();
inline string place(const string &own, const string &usual) { return data.empty() ? root + "/" + usual : data + "/" + own; }
inline string card(int slot) { return slot == 2 ? place("memcard2.ps2", "games/sdbz/memcard2.ps2") : place("memcard.ps2", "games/sdbz/memcard.ps2"); }
inline string backups() { return place("save-backups", "games/sdbz/save-backups"); }
inline string game_log() { return place("logs/last_run.log", "games/sdbz/last_run.log"); }
inline string install_log() { return place("logs/install.log", "games/sdbz/install.log"); }
inline string ini() { return place("game_settings.ini", "game_settings.ini"); }
inline string own_file() { return place("launcher.ini", "launcher/launcher.ini"); }
inline string exe() { return root + "/build/native-sdbz/ps2run"; }
inline string stamp() { return root + "/build/native-sdbz/prepared.txt"; }
inline bool installed() { return exists(exe()) && exists(root + "/games/sdbz/disc/SLUS_214.42"); }

inline string get(const string &file, const string &key, const string &otherwise) {
    for (const string &l : lines(read(file))) { size_t e = l.find('='); if (e != string::npos && trim(l.substr(0, e)) == key) return trim(l.substr(e + 1)); }
    return otherwise;
}
inline bool set(const string &file, const string &key, const string &value) {
    std::vector<string> l = lines(read(file)); bool done = false;
    for (string &x : l) { size_t e = x.find('='); if (e != string::npos && trim(x.substr(0, e)) == key) { x = key + " = " + value; done = true; } }
    if (!done) { auto s = std::find_if(l.begin(), l.end(), [](const string &x) { return trim(x) == "[recomp]"; }); if (s == l.end()) { l.insert(l.begin(), "[recomp]"); s = l.begin(); } l.insert(s + 1, key + " = " + value); }
    string t; for (const string &x : l) t += x + "\n"; return write(file, t);
}

// The folders and the settings file. An update must not bring a settings file: it would replace the player's.
inline void ensure() {
    std::error_code e;
    for (const string &f : {card(1), game_log(), ini(), own_file()}) fs::create_directories(fs::path(f).parent_path(), e);
    if (!exists(ini())) write(ini(), string("; Settings of the game. Change them in the launcher. Values are read at startup.\n\n[recomp]\nresolution = 1280x720\nscreen_mode = ") + (env("SteamDeck") == "1" ? "Borderless" : "Windowed") +
        "\naspect = 4:3\nfps = 30\nretime = Off\nrenderer = WebGPU\ngsdx_api = Auto\ntexture_filter = Bilinear\naniso = Off\nmtvu = Off\nvsync = On\n");
    if (starts(get(ini(), "gsdx_api", "Auto"), "D3D")) set(ini(), "gsdx_api", "Auto");   // settings that came from Windows
}

// empty when it is the right disc, otherwise what is wrong
inline string wrong(const string &iso) {
    std::ifstream f(iso, std::ios::binary); if (!f) return "The disc image could not be read.";
    std::vector<unsigned char> d(2048); f.seekg(16 * 2048);
    if (!f.read((char *)d.data(), 2048) || std::memcmp(&d[1], "CD001", 5)) return "That file is not a PlayStation 2 disc image (.iso).";
    auto u32 = [&](int at) { return (std::uint32_t)d[at] | (std::uint32_t)d[at + 1] << 8 | (std::uint32_t)d[at + 2] << 16 | (std::uint32_t)d[at + 3] << 24; };
    const std::uint32_t where = u32(158), size = std::min<std::uint32_t>(u32(166), 1u << 20);
    string dir(size, 0); f.seekg((std::streamoff)where * 2048); f.read(dir.data(), size);
    if (dir.find("SLUS_214.42") != string::npos) return "";
    for (size_t i = 0; i + 11 <= dir.size(); ++i)
        if (dir[i] == 'S' && (dir[i + 1] == 'L' || dir[i + 1] == 'C') && std::isupper((unsigned char)dir[i + 2]) && std::isupper((unsigned char)dir[i + 3]) && dir[i + 4] == '_' && dir[i + 8] == '.')
            return "That is another disc (" + dir.substr(i, 4) + "-" + dir.substr(i + 5, 3) + dir.substr(i + 9, 2) + "). It must be the US Super Dragon Ball Z, SLUS-21442.";
    return "That disc image is not Super Dragon Ball Z for PlayStation 2.";
}

// ---- programs ----

// The environment for the game or the build: nothing of ours (PS2_...) left over from outside.
inline std::vector<string> environment(const Env &more, bool clean) {
    std::vector<string> r;
    for (char **e = environ; *e; ++e) { const string s = *e, k = s.substr(0, s.find('=')); if (!starts(k, "PS2_") && !more.count(k) && !(clean && (k == "LD_PRELOAD" || k == "LD_LIBRARY_PATH" || starts(k, "PYTHON")))) r.push_back(s); }
    for (auto &m : more) r.push_back(m.first + "=" + m.second);
    return r;
}
// Starts a program in the game's folder. Its words go to `out` (a file), or to the pipe that `*pipe_end` gets. `own_group`: it can be stopped with everything it started, and lives on without us.
inline pid_t launch(const std::vector<string> &args, const std::vector<string> &environ_, const string &out, int *pipe_end, bool own_group) {
    int p[2] = {-1, -1}; if (pipe_end && pipe2(p, O_CLOEXEC)) return -1;
    std::vector<char *> a, e; for (auto &s : args) a.push_back(const_cast<char *>(s.c_str())); a.push_back(nullptr); for (auto &s : environ_) e.push_back(const_cast<char *>(s.c_str())); e.push_back(nullptr);
    const pid_t id = fork();
    if (id == 0) {
        if (own_group) setsid();
        if (chdir(root.c_str())) _exit(126);
        const int nothing = open("/dev/null", O_RDWR); dup2(nothing, 0);
        const int to = pipe_end ? p[1] : out.empty() ? nothing : open(out.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (to >= 0) { dup2(to, 1); dup2(to, 2); }
        for (int k = 3; k < 256; ++k) if (k != p[1]) close(k);
        execvpe(a[0], a.data(), e.data()); _exit(127);
    }
    if (pipe_end) { close(p[1]); if (id < 0) close(p[0]); else *pipe_end = p[0]; }
    return id;
}
inline void stop_group(pid_t id) { if (id > 0) { kill(-id, SIGTERM); usleep(200000); kill(-id, SIGKILL); } }
inline int code_of(int status) { return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status); }

// ---- building ----

// What the build says, as a part of the whole and a line for the player.
struct Progress {
    double part = 0; string text = "Reading the disc...", last;
    void says(const string &t) {
        if (!trim(t).empty()) last = trim(t);
        const size_t b = t.find("/6]"); int done = 0, all = 0; char rest = 0;
        if (b != string::npos && b >= 2 && t[b - 2] == '[' && std::isdigit((unsigned char)t[b - 1])) {
            const int at = t[b - 1] - '0'; text = at == 1 ? "Reading the disc..." : at < 5 ? "Translating the game..." : at == 5 ? "Preparing the graphics programs..." : "Building the game: this is the long part."; part = std::max(part, at * 0.012);
        } else if (std::sscanf(t.c_str(), " %d/%d %c", &done, &all, &rest) == 2 && all > 0) { part = 0.08 + 0.87 * done / all; text = "Building the game: " + std::to_string(done) + " of " + std::to_string(all) + " parts."; }
        else if (starts(t, "linking")) { part = 0.96; text = "Putting the parts together..."; }
        else if (starts(t, "built")) { part = 0.98; text = "Starting it once as a test..."; }
    }
};

inline string python() {
    for (const string &p : {root + "/toolchain/python/bin/python3", string("/usr/bin/python3"), string("/usr/local/bin/python3"), string("/bin/python3")}) if (access(p.c_str(), X_OK) == 0) return p;
    return "";
}
// empty when the game can be built here, otherwise why not
inline string hindrance() {
    if (std::any_of(root.begin(), root.end(), [](char c) { return (unsigned char)c > 126; }) || root.size() > 120) return "Move this folder to a short path without accents first, for example ~/SDBZ.";
    if (access((root + "/games").c_str(), W_OK) && access(root.c_str(), W_OK)) return "This folder cannot be written to. Move it into your home folder first.";
    std::error_code e; const auto s = fs::space(root, e); if (!e && s.available < (4ull << 30)) return "There is not enough space: about 4 GB must be free on this drive.";
    if (!exists(root + "/toolchain/zig/zig")) return "The build tools are missing: toolchain/zig. Unpack the whole download again.";
    if (python().empty()) return "Python 3 is missing. Install the package \"python3\" with your system's software manager, then try again.";
    if (read("/proc/cpuinfo").find(" avx2") == string::npos) return "This processor is too old: the game needs AVX2 (Intel or AMD from about 2013 or newer).";
    return "";
}
inline std::vector<string> builder(const string &iso) {
    const long cores = sysconf(_SC_NPROCESSORS_ONLN); const double gb = (double)sysconf(_SC_PHYS_PAGES) * sysconf(_SC_PAGESIZE) / (1 << 30);
    const int jobs = (int)std::max(2.0, std::min<double>(cores - 2, gb / 1.5));   // about 1.5 GB for each
    return {python(), "-I", "-u", "-X", "utf8", "scripts/port_win.py", "sdbz", iso, "--no-explore", "--jobs", std::to_string(jobs)};
}
inline std::vector<string> builder_environment() {
    Env m; if (!data.empty()) m["ZIG_GLOBAL_CACHE_DIR"] = m["ZIG_LOCAL_CACHE_DIR"] = data + "/cache/zig";   // not in the user's own folders
    return environment(m, true);
}
// The same as long as nothing that the game is built from has changed.
inline string built_from(const string &iso) {
    std::uint64_t h = 1469598103934665603ull; auto add = [&](const string &t) { for (unsigned char c : t) h = (h ^ c) * 1099511628211ull; };
    std::error_code e; add("disc " + std::to_string(fs::file_size(iso, e)) + "\n");
    std::vector<string> f{root + "/games/sdbz/entries.txt"};
    for (const char *d : {"host", "runtime", "menu", "scripts", "steam", "third_party/GekkoNet", "toolchain/bin"})
        if (exists(root + "/" + d)) for (auto &x : fs::recursive_directory_iterator(root + "/" + d, e)) if (x.is_regular_file(e) && x.path().string().find("__pycache__") == string::npos) f.push_back(x.path().string());
    std::sort(f.begin(), f.end());
    for (auto &x : f) if (exists(x)) { add(x.substr(root.size()) + " "); add(read(x)); }
    char t[32]; std::snprintf(t, sizeof t, "linux-%016llx", (unsigned long long)h); return t;
}
// Gone before a build starts and written after it worked, so a build that was cut short never looks finished.
inline void unfinished() { std::error_code e; fs::remove(stamp(), e); }
inline void finished(const string &iso) { write(stamp(), built_from(iso) + "\n"); }
inline bool current(const string &iso) { return installed() && exists(stamp()) && trim(read(stamp())) == built_from(iso); }

inline int prepare(const string &iso) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    string bad = iso.empty() ? "No disc image was given." : wrong(iso);
    if (!bad.empty()) { std::printf("wrong-input game %s\n", bad.c_str()); return 2; }
    ensure();
    if (current(iso)) { std::puts("progress 1 Already built"); return 0; }
    bad = hindrance(); if (!bad.empty()) { std::puts(bad.c_str()); return 3; }
    unfinished(); Progress p; std::printf("progress 0 %s\n", p.text.c_str()); string said;
    int from = -1; const pid_t id = launch(builder(iso), builder_environment(), "", &from, false); if (id < 0) { std::puts("The builder did not start."); return 1; }
    FILE *in = fdopen(from, "r"); std::ofstream log(install_log()); char buffer[8192];
    while (std::fgets(buffer, sizeof buffer, in)) {
        string l = buffer; while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
        log << l << std::endl; std::puts(l.c_str()); p.says(l);
        char now[200]; std::snprintf(now, sizeof now, "progress %.3f %s", p.part, p.text.c_str()); if (now != said) std::puts((said = now).c_str());
    }
    std::fclose(in); int status = 0; waitpid(id, &status, 0);
    if (code_of(status) || !installed()) { std::printf("The game could not be built: %s\n", p.last.c_str()); return 1; }
    finished(iso); std::puts("progress 1 Ready"); return 0;
}

// ---- starting ----

inline Env game_environment() {
    // the picture settings that Windows uses too: without them every see-through part copies the whole picture first
    return {{"PS2_NO_RETIME", "1"}, {"PS2_GS_BACKEND", "gsdx"}, {"PS2_GS_BACKEND_BIN", root + "/build/native-sdbz/gsdx/pcsx2-gsrunner"}, {"PS2_SETTINGS", ini()}, {"PS2_GS_OPTS", "OverrideTextureBarriers=-1,accurate_blending_unit=0"}};
}
inline std::vector<string> game_line(const string &iso) {
    std::vector<string> a{exe(), "games/sdbz/disc/SLUS_214.42", "--disc", iso, "--ntsc", "--window"};
    if (env("RECOMPLAUNCHER_MODE") == "bigpicture") a.push_back("--fullscreen");
    for (const string &s : {string("--memcard"), card(1), string("--memcard2"), card(2)}) a.push_back(s);
    return a;
}
inline int play(const string &iso) {
    if (!installed()) return 20;
    if (iso.empty() || !wrong(iso).empty()) return 21;
    ensure(); const pid_t id = launch(game_line(iso), environment(game_environment(), false), game_log(), nullptr, false); if (id < 0) return 22;
    int status = 0; while (waitpid(id, &status, 0) < 0 && errno == EINTR) {}
    return code_of(status) == 127 || code_of(status) == 126 ? 22 : code_of(status);
}
}
