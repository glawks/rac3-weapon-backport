// SPDX-License-Identifier: GPL-3.0-or-later
// The Stage 0 probe (see probe/README.md): a development mod, not a weapon. It writes nothing to the
// game's memory except the room it borrows on the game's stack for a line test.

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

namespace {

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

constexpr const char* kModId = "rac3-weapons-probe";
constexpr float kPi = 3.14159265f;

openrac::Mod* g_mod = nullptr;
fs::path g_results;

// RAC2's CollLine: (start, end, mode, moby to ignore, 0) with game addresses of two 16-byte vectors.
// Not 0 when the line meets something. Called as blaster-example calls it.
using CollLineFn = int (*)(int, int, int, int, int);
CollLineFn g_coll_line = nullptr;
float g_ticks_per_second = 60.0f;

enum Action : std::uint32_t { kCollision = 1, kTiming, kModels, kInfoCollision, kInfoTiming, kInfoModels };
bool g_want_collision = false, g_want_timing = false, g_want_models = false;
std::uint32_t g_loads = 0;

struct Vec {
    float x = 0, y = 0, z = 0;
};
Vec add(Vec a, Vec b, float k = 1.0f) { return {a.x + b.x * k, a.y + b.y * k, a.z + b.z * k}; }

void report(const char* format, ...) {
    char line[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof line, format, args);
    va_end(args);
    g_mod->info(line);
    if (!g_results.empty()) {
        std::ofstream out(g_results, std::ios::app);
        out << line << '\n';
    }
}

// The menu's rows may only change during load and at the tick boundary: the text waits here until then.
std::vector<std::pair<Action, std::string>> g_rows;
void show(Action row, std::string text) { g_rows.emplace_back(row, std::move(text)); }
void write_rows() {
    for (const auto& [row, text] : g_rows) g_mod->menu_look(row, OPENRAC_DEVELOPER_MENU_INFO, text.c_str());
    g_rows.clear();
}

bool line_hits(Vec from, Vec to) {
    const openrac::StackFrame room(*g_mod, 32);
    const openrac::gaddr at = room.address();
    const float v[8] = {from.x, from.y, from.z, 0.0f, to.x, to.y, to.z, 0.0f};
    for (std::uint32_t i = 0; i < 8; ++i) g_mod->memory().write<float>(at + i * 4, v[i]);
    return g_coll_line(static_cast<int>(at), static_cast<int>(at + 16), 0, 0, 0) != 0;
}

// How far along `direction` (a unit vector) the first hit is, or -1 for none within `range`.
float hit_distance(Vec from, Vec direction, float range) {
    if (!line_hits(from, add(from, direction, range))) return -1.0f;
    float clear = 0.0f, blocked = range;
    for (int i = 0; i < 16; ++i) {
        const float middle = 0.5f * (clear + blocked);
        (line_hits(from, add(from, direction, middle)) ? blocked : clear) = middle;
    }
    return blocked;
}

struct Hero {
    Vec at;
    float yaw = 0;
};
bool hero(Hero& out) {
    openrac_pose pose{};
    if (!g_mod->hero_pose(pose)) return false;
    out = {{pose.position[0], pose.position[1], pose.position[2]}, pose.rotation[2]};
    return true;
}

// ---- 1. Line collision ----------------------------------------------------------------------------

void check_collision(const Hero& h) {
    report("collision: hero at %.2f %.2f %.2f, yaw %.2f, level %d", h.at.x, h.at.y, h.at.z, h.yaw,
           g_mod->play_status().level);
    int ground = 0;
    for (int i = 0; i < 8; ++i) {
        // Beside the hero, not through it: no moby is ignored here.
        const float a = h.yaw + static_cast<float>(i) * kPi / 4.0f;
        const Vec out{std::cos(a), std::sin(a), 0.0f};
        const Vec from = add(add(h.at, out, 1.5f), {0, 0, 1}, 2.0f);
        const float down = hit_distance(from, {0, 0, -1}, 20.0f);
        const float side = hit_distance(from, out, 60.0f);
        if (down > 0.0f) ++ground;
        report("collision: %3d degrees: ground %.3f below the hero's height, first hit outward %.3f", i * 45,
               down < 0.0f ? -1.0f : down - 2.0f, side);
    }
    const bool sky = line_hits(add(h.at, {0, 0, 1}, 4.0f), add(h.at, {0, 0, 1}, 4.5f));
    report("collision: ground found on %d of 8 sides; short line in the air above hits: %s", ground, sky ? "yes" : "no");
    show(kInfoCollision, std::to_string(ground) + " of 8 sides found ground");
}

// ---- 2. Missile timing ----------------------------------------------------------------------------

constexpr std::array<int, 5> kCounts = {0, 16, 32, 48, 64};  // 0: the game alone, to compare with
constexpr int kRunTicks = 240;

struct Missile {
    Vec at, direction;
    int prop = -1;
};
struct Timing {
    bool running = false;
    std::size_t run = 0;
    int tick = 0;
    std::vector<Missile> missiles;
    double line_us = 0, line_worst = 0, prop_us = 0, prop_worst = 0, gap_us = 0, gap_worst = 0;
    int hits = 0;
    Clock::time_point last;
} g_timing;

double micros(Clock::duration d) { return std::chrono::duration<double, std::micro>(d).count(); }

void drop_missiles() {
    for (const Missile& m : g_timing.missiles)
        if (m.prop >= 0) g_mod->prop_remove(m.prop);
    g_timing.missiles.clear();
}

void launch(Missile& m, const Hero& h, std::size_t i) {
    const float a = h.yaw + (static_cast<float>(i % 16) - 7.5f) * 0.1f;
    const float up = 0.05f * static_cast<float>(i / 16);
    const float n = 1.0f / std::sqrt(1.0f + up * up);
    m.direction = {std::cos(a) * n, std::sin(a) * n, up * n};
    m.at = add(add(h.at, m.direction, 1.5f), {0, 0, 1}, 1.2f);
}

void start_run(const Hero& h) {
    Timing& t = g_timing;
    drop_missiles();
    t.tick = 0;
    t.hits = 0;
    t.line_us = t.line_worst = t.prop_us = t.prop_worst = t.gap_us = t.gap_worst = 0;
    t.missiles.resize(static_cast<std::size_t>(kCounts[t.run]));
    int missing = 0;
    for (std::size_t i = 0; i < t.missiles.size(); ++i) {
        launch(t.missiles[i], h, i);
        t.missiles[i].prop = g_mod->prop_create("assets/missile.glb");
        if (t.missiles[i].prop < 0) ++missing;
    }
    if (missing) report("timing: %d of %d missile props could not be made", missing, kCounts[t.run]);
}

void run_timing(const Hero& h) {
    Timing& t = g_timing;
    const Clock::time_point begin = Clock::now();
    // The first ticks load the mesh: they are left out of the figures.
    const bool counted = t.tick >= 30;
    if (counted) {
        const double gap = micros(begin - t.last);
        t.gap_us += gap;
        t.gap_worst = std::max(t.gap_worst, gap);
    }
    t.last = begin;

    const float step = 50.0f / g_ticks_per_second;  // RAC3's shot speed, 50 units a second
    for (std::size_t i = 0; i < t.missiles.size(); ++i) {
        Missile& m = t.missiles[i];
        const Vec next = add(m.at, m.direction, step);
        const bool hit = line_hits(m.at, next);
        m.at = next;
        const Vec away = add(m.at, h.at, -1.0f);
        if (hit) ++t.hits;
        if (hit || away.x * away.x + away.y * away.y + away.z * away.z > 60.0f * 60.0f) launch(m, h, i);
    }
    const Clock::time_point lines = Clock::now();
    for (const Missile& m : t.missiles) {
        if (m.prop < 0) continue;
        const float yaw = std::atan2(m.direction.y, m.direction.x);
        const float at[3] = {m.at.x, m.at.y, m.at.z};
        const float turn[4] = {0, 0, std::sin(yaw / 2), std::cos(yaw / 2)};
        g_mod->prop_pose(m.prop, at, turn);
    }
    const Clock::time_point props = Clock::now();
    if (counted) {
        const double line = micros(lines - begin), prop = micros(props - lines);
        t.line_us += line;
        t.line_worst = std::max(t.line_worst, line);
        t.prop_us += prop;
        t.prop_worst = std::max(t.prop_worst, prop);
    }
    if (++t.tick < kRunTicks) return;

    const double n = kRunTicks - 30;
    report("timing: %2d missiles: line tests %.1f us a tick (worst %.1f), props %.1f us (worst %.1f), "
           "tick to tick %.2f ms (worst %.2f), %d hits",
           kCounts[t.run], t.line_us / n, t.line_worst, t.prop_us / n, t.prop_worst, t.gap_us / n / 1000.0,
           t.gap_worst / 1000.0, t.hits);
    if (++t.run < kCounts.size()) {
        start_run(h);
        return;
    }
    drop_missiles();
    t.running = false;
    report("timing: done");
    show(kInfoTiming, "done, see results.txt");
}

// ---- 3. The player's own RAC3 models --------------------------------------------------------------

struct Model {
    const char* what;
    int moby_class;
    float scale;  // the class's scale in the prepared data's manifest.json
    int place;
};
// Classes and scales read from prepared NTSC-U data, level 1 (docs/ry3no).
constexpr Model kShownModels[] = {
    {"V1 gun", 6257, 0.0494892f, 0},       {"V4 gun", 6257, 0.0494892f, 1},
    {"V4 part 1", 200112, 0.0494892f, 1},  {"V4 part 2", 200113, 0.0494892f, 1},
    {"V4 part 3", 200114, 0.0494892f, 1},  {"RYNOCIRATOR", 7649, 0.0570947f, 2},
    {"V1 missile", 6259, 0.0773091f, 3},   {"V2 missile (drawn 10 times larger)", 7630, 0.0198346f, 4},
};
std::vector<int> g_model_props;

bool read_file(const fs::path& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return !out.empty();
}

// Writes under a temporary name first, so an interrupted copy is never taken for a whole one.
bool write_file(const fs::path& path, const std::string& data) {
    std::error_code e;
    fs::create_directories(path.parent_path(), e);
    fs::path part = path;
    part += ".part";
    {
        std::ofstream out(part, std::ios::binary | std::ios::trunc);
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        if (!out.flush()) return false;
    }
    fs::rename(part, path, e);
    return !e;
}

// The "../textures/<name>.png" pictures a prepared .glb names.
std::vector<std::string> picture_names(const std::string& glb) {
    static const std::string kFolder = "\"../textures/";
    std::vector<std::string> names;
    for (std::size_t at = glb.find(kFolder); at != std::string::npos; at = glb.find(kFolder, at)) {
        at += kFolder.size();
        const std::size_t end = glb.find('"', at);
        if (end == std::string::npos) break;
        const std::string name = glb.substr(at, end - at);
        if (name.find_first_of("/\\:") == std::string::npos) names.push_back(name);
        at = end;
    }
    return names;
}

// Copies one model and its pictures into cache/ in this mod's folder. "" and a report when it cannot.
std::string copy_model(const fs::path& level, const fs::path& own, int moby_class) {
    const std::string name = "moby_" + std::to_string(moby_class) + ".glb";
    std::string glb;
    if (!read_file(level / "mobys" / name, glb)) {
        report("models: no %s in the prepared data", name.c_str());
        return "";
    }
    if (!write_file(own / "cache/mobys" / name, glb)) {
        report("models: cannot write %s into the mod's folder", name.c_str());
        return "";
    }
    for (const std::string& picture : picture_names(glb)) {
        std::string png;
        if (!read_file(level / "textures" / picture, png) || !write_file(own / "cache/textures" / picture, png))
            report("models: %s: picture %s was not copied", name.c_str(), picture.c_str());
    }
    return "cache/mobys/" + name;
}

void toggle_models(const Hero& h) {
    if (!g_model_props.empty()) {
        for (const int id : g_model_props) g_mod->prop_remove(id);
        g_model_props.clear();
        show(kInfoModels, "cleared");
        return;
    }
    std::string data;
    const int got = g_mod->game_data_dir("rac3", data);
    if (got <= 0) {
        report("models: no prepared RAC3 data (%d)", got);
        show(kInfoModels, "no prepared RAC3 data");
        return;
    }
    const std::string plugins = g_mod->plugins_folder();
    const fs::path own = fs::u8path(plugins) / kModId;
    std::error_code e;
    fs::path level;
    for (const char* version : {"ntsc", "pal"}) {
        const fs::path candidate = fs::u8path(data) / "port" / version / "level_01";
        if (level.empty() && fs::is_directory(candidate, e)) level = candidate;
    }
    if (plugins.empty() || level.empty()) {
        report("models: %s", plugins.empty() ? "the mod's folder is unknown" : "RAC3's levels are not ready");
        show(kInfoModels, "not available");
        return;
    }

    const Vec ahead{std::cos(h.yaw), std::sin(h.yaw), 0.0f}, side{-ahead.y, ahead.x, 0.0f};
    int shown = 0;
    for (const Model& m : kShownModels) {
        const std::string path = copy_model(level, own, m.moby_class);
        const int id = path.empty() ? -1 : g_mod->prop_create(path);
        if (id < 0) {
            report("models: %s (class %d): not shown", m.what, m.moby_class);
            continue;
        }
        const Vec at = add(add(add(h.at, ahead, 4.0f), side, (2.0f - static_cast<float>(m.place)) * 1.6f), {0, 0, 1}, 1.5f);
        const float place[3] = {at.x, at.y, at.z};
        const float turn[4] = {0, 0, std::sin(h.yaw / 2), std::cos(h.yaw / 2)};
        const bool posed = g_mod->prop_pose(id, place, turn, m.scale);
        report("models: %s (class %d): %s", m.what, m.moby_class, posed ? "shown" : "made, but not placed");
        g_model_props.push_back(id);
        if (posed) ++shown;
    }
    show(kInfoModels, std::to_string(shown) + " of " + std::to_string(std::size(kShownModels)) + " shown");
}

// ---- The mod --------------------------------------------------------------------------------------

void on_tick_boundary() {
    while (const std::uint32_t action = g_mod->take_developer_menu_action()) {
        g_want_collision |= action == kCollision;
        g_want_timing |= action == kTiming;
        g_want_models |= action == kModels;
    }
    write_rows();
}

void on_frame() {
    Hero h;
    if (!hero(h)) return;
    const std::uint32_t loads = g_mod->play_status().loads;
    if (loads != g_loads) {
        // The props went with their level.
        g_loads = loads;
        g_timing = Timing{};
        g_model_props.clear();
    }
    if (g_want_collision) check_collision(h);
    if (g_want_models) toggle_models(h);
    if (g_want_timing && !g_timing.running) {
        g_timing.running = true;
        g_timing.run = 0;
        show(kInfoTiming, "running, about 20 seconds");
        start_run(h);
    } else if (g_timing.running) {
        run_timing(h);
    }
    g_want_collision = g_want_timing = g_want_models = false;
}

void load(openrac::Mod& mod) {
    g_mod = &mod;
    const std::string disc = mod.api().version;
    const char* name = disc == "ntsc" ? "func_002761F8" : disc == "pal" ? "func_00276098" : "func_00276208";
    g_ticks_per_second = disc == "pal" ? 50.0f : 60.0f;
    g_coll_line = mod.required_function<CollLineFn>(name);

    const std::string data = mod.data_dir();
    if (!data.empty()) g_results = fs::u8path(data) / "results.txt";

    static const openrac_developer_menu_item rows[] = {
        {"1. Check line collision", nullptr, kCollision, "Run (stand on flat, open ground)"},
        {"2. Time test missiles", nullptr, kTiming, "Run (stand on flat, open ground)"},
        {"3. Show or clear RY3NO models", nullptr, kModels, "Run (stand on flat, open ground)"},
        {"Line collision", nullptr, kInfoCollision, "Results"},
        {"Test missiles", nullptr, kInfoTiming, "Results"},
        {"RY3NO models", nullptr, kInfoModels, "Results"},
    };
    if (!mod.developer_menu("RAC3 probe", rows, static_cast<std::uint32_t>(std::size(rows))))
        throw openrac::Error("this OpenRAC has no mod tabs in its menu");
    for (const Action row : {kInfoCollision, kInfoTiming, kInfoModels}) show(row, "not run");
    write_rows();

    mod.on_tick_boundary([](std::uint32_t) { on_tick_boundary(); });
    mod.on_frame([] { on_frame(); });
    report("probe 0.1.0 loaded: disc %s, CollLine %s, OpenRAC interface 1.%u", disc.c_str(), name,
           static_cast<unsigned>(mod.api().api_minor));
}

}  // namespace

OPENRAC_MOD_CPP("rac3-weapons-probe", "0.1.0", load)
