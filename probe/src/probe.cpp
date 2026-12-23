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

enum Action : std::uint32_t { kCollision = 1, kTiming, kModels, kLens, kInfoCollision, kInfoTiming, kInfoModels, kInfoLens };
bool g_want_collision = false, g_want_timing = false, g_want_models = false, g_want_lens = false;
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

// ---- 4. A lens that bends the picture behind it ---------------------------------------------------

// RAC3's black hole bends what is behind it. Each press shows the next way a mod may do that in RAC2, in
// one place in front of the hero until the level or the way changes.
enum class Lens { Off, Game, Mesh, Haze, Count };
constexpr const char* kLensNames[] = {"off", "A: RAC2's own bent picture", "B: a mesh of our own", "C: OpenRAC's heat haze"};
constexpr float kLensSize = 2.5f;

// gfx_draw_billboard_quad_with_uv (func_002820D0), draw_world_quad (func_00280B90) and
// gfx_world_to_screen_unit (func_0027C768) in rac2-decomp. Pointers are addresses in the game's memory.
using BentPictureFn = void (*)(int position, int opacity, int uv, float size, float inset, float nearer);
using WorldQuadFn = void (*)(int record, int matrix, int arg);
using ToScreenFn = void (*)(int point, int x, int y);
BentPictureFn g_bent_picture = nullptr;
WorldQuadFn g_world_quad = nullptr;
ToScreenFn g_to_screen = nullptr;

Lens g_lens = Lens::Off;
Vec g_lens_at;
int g_lens_ticks = 0;

Vec minus(Vec a, Vec b) { return add(a, b, -1.0f); }
Vec crossed(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec unit(Vec a) {
    const float n = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
    return n > 1e-6f ? Vec{a.x / n, a.y / n, a.z / n} : Vec{1, 0, 0};
}

// What draw_world_quad reads: two corners along one side, then the two across from them.
struct QuadRecord {
    float corner[4][4];
    std::uint32_t colour[4];
    float uv[4][2];
    std::uint64_t clamp, tex0, tex1, alpha;
};
static_assert(sizeof(QuadRecord) == 0x90);

struct ScreenPoint {
    float x = 0, y = 0;
};
ScreenPoint on_screen(Vec p) {
    const openrac::StackFrame room(*g_mod, 32);
    const openrac::gaddr at = room.address();
    const float v[4] = {p.x, p.y, p.z, 1.0f};
    g_mod->memory().write(at, v);
    g_to_screen(static_cast<int>(at), static_cast<int>(at + 16), static_cast<int>(at + 20));
    return {g_mod->memory().read<float>(at + 16), g_mod->memory().read<float>(at + 20)};
}

// The eye, where shared/camera.hpp of the weapons mod reads it.
Vec eye() {
    const std::string disc = g_mod->api().version;
    const openrac::gaddr at =
        g_mod->relocate_level(0, disc == "pal" ? 0x001B8E00 : disc == "ntsc2" ? 0x001B8D40 : 0x001B8DC0);
    return {g_mod->memory().read<float>(at), g_mod->memory().read<float>(at + 4), g_mod->memory().read<float>(at + 8)};
}

// A disc facing the eye. Each point shows the picture from nearer to its middle, less so towards the
// rim, where it also fades out: no mask is needed.
void draw_mesh() {
    constexpr int kRings = 6, kSides = 20;
    const Vec front = unit(minus(eye(), g_lens_at)), side = unit(crossed({0, 0, 1}, front)), up = crossed(front, side);
    struct Point {
        Vec at;
        ScreenPoint uv;
        std::uint32_t colour;
    };
    const ScreenPoint middle = on_screen(g_lens_at);
    static std::array<std::array<Point, kSides + 1>, kRings + 1> points;
    for (int r = 0; r <= kRings; ++r) {
        const float out = static_cast<float>(r) / kRings;
        const auto opacity = static_cast<std::uint32_t>(128.0f * std::min(1.0f, 2.0f * (1.0f - out)));
        for (int s = 0; s <= kSides; ++s) {
            const float a = 2.0f * kPi * static_cast<float>(s % kSides) / kSides;
            Point& p = points[static_cast<std::size_t>(r)][static_cast<std::size_t>(s)];
            p.at = add(add(g_lens_at, side, std::cos(a) * out * kLensSize), up, std::sin(a) * out * kLensSize);
            const ScreenPoint own = on_screen(p.at);
            const float kept = 0.3f + 0.7f * out;
            p.uv = {std::clamp(middle.x + (own.x - middle.x) * kept, 0.0f, 1.0f),
                    std::clamp(middle.y + (own.y - middle.y) * kept, 0.0f, 1.0f)};
            p.colour = opacity << 24 | 0x808080;
        }
    }
    const openrac::StackFrame room(*g_mod, sizeof(QuadRecord));
    QuadRecord q{};
    // GetEffectTextureDescriptor(-1)'s, but for the block, which OpenRAC does not look at.
    q.tex0 = 0x620210000;
    // gfx_init_quad_packet_state's, with the plain blend: by the quad's own opacity.
    q.tex1 = 0xFF9000000260;
    q.alpha = std::uint64_t{0x80} << 32 | 0x44;
    for (std::size_t r = 0; r < kRings; ++r) {
        for (std::size_t s = 0; s < kSides; ++s) {
            const Point* const corners[] = {&points[r][s], &points[r][s + 1], &points[r + 1][s], &points[r + 1][s + 1]};
            for (int i = 0; i < 4; ++i) {
                const Point& p = *corners[i];
                q.corner[i][0] = p.at.x, q.corner[i][1] = p.at.y, q.corner[i][2] = p.at.z, q.corner[i][3] = 1.0f;
                q.colour[i] = p.colour;
                q.uv[i][0] = p.uv.x, q.uv[i][1] = p.uv.y;
            }
            g_mod->memory().write(room.address(), q);
            g_world_quad(static_cast<int>(room.address()), 0, 0);
        }
    }
}

void next_lens(const Hero& h) {
    if (g_lens == Lens::Haze) g_mod->haze_set({});
    g_lens = static_cast<Lens>((static_cast<int>(g_lens) + 1) % static_cast<int>(Lens::Count));
    g_lens_ticks = 0;
    g_lens_at = add(add(h.at, {std::cos(h.yaw), std::sin(h.yaw), 0}, 7.0f), {0, 0, 1}, 2.0f);
    const char* const name = kLensNames[static_cast<int>(g_lens)];
    const bool there = g_lens == Lens::Game ? g_bent_picture != nullptr
                       : g_lens == Lens::Mesh ? g_world_quad != nullptr && g_to_screen != nullptr
                                              : true;
    report("lens: %s%s", name, there ? "" : ": this OpenRAC has no such function");
    if (g_lens == Lens::Haze) {
        const bool taken = g_mod->haze_set({{{g_lens_at.x, g_lens_at.y, g_lens_at.z}, kLensSize, 0.3f}});
        report("lens: haze %s", taken ? "taken" : "refused");
    }
    if (there && g_to_screen != nullptr) {
        const ScreenPoint p = on_screen(g_lens_at);
        const Vec e = eye();
        report("lens: at %.2f %.2f %.2f, on screen %.3f %.3f, eye %.2f %.2f %.2f", g_lens_at.x, g_lens_at.y, g_lens_at.z,
               p.x, p.y, e.x, e.y, e.z);
    }
    show(kInfoLens, there ? name : "not available");
    if (!there) g_lens = Lens::Off;
}

void draw_lens() {
    if (g_lens != Lens::Game && g_lens != Lens::Mesh) return;
    const Clock::time_point begin = Clock::now();
    if (g_lens == Lens::Mesh) {
        draw_mesh();
    } else {
        const openrac::StackFrame room(*g_mod, 16);
        const float at[4] = {g_lens_at.x, g_lens_at.y, g_lens_at.z, 1.0f};
        g_mod->memory().write(room.address(), at);
        // Bent by 0.08 of the screen, as RAC2's own weapons have it.
        g_bent_picture(static_cast<int>(room.address()), 0x80, 0, kLensSize, 0.08f, 0.0f);
    }
    if (++g_lens_ticks == 60) report("lens: drawn for 60 ticks, the last in %.0f us", micros(Clock::now() - begin));
}

// ---- The mod --------------------------------------------------------------------------------------

void on_tick_boundary() {
    while (const std::uint32_t action = g_mod->take_developer_menu_action()) {
        g_want_collision |= action == kCollision;
        g_want_timing |= action == kTiming;
        g_want_models |= action == kModels;
        g_want_lens |= action == kLens;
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
        g_lens = Lens::Off;
    }
    if (g_want_lens) next_lens(h);
    draw_lens();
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
    g_want_collision = g_want_timing = g_want_models = g_want_lens = false;
}

void load(openrac::Mod& mod) {
    g_mod = &mod;
    const std::string disc = mod.api().version;
    const char* name = disc == "ntsc" ? "func_002761F8" : disc == "pal" ? "func_00276098" : "func_00276208";
    g_ticks_per_second = disc == "pal" ? 50.0f : 60.0f;
    g_coll_line = mod.required_function<CollLineFn>(name);

    const auto pick = [&](const char* ntsc, const char* pal, const char* ntsc2) {
        return disc == "ntsc" ? ntsc : disc == "pal" ? pal : ntsc2;
    };
    g_bent_picture = mod.function<BentPictureFn>(pick("func_002820D0", "func_00282990", "func_00282A80"));
    g_world_quad = mod.function<WorldQuadFn>(pick("func_00280B90", "func_00281450", "func_00281540"));
    g_to_screen = mod.function<ToScreenFn>(pick("func_0027C768", "func_0027CC50", "func_0027CDC8"));

    const std::string data = mod.data_dir();
    if (!data.empty()) g_results = fs::u8path(data) / "results.txt";

    static const openrac_developer_menu_item rows[] = {
        {"1. Check line collision", nullptr, kCollision, "Run (stand on flat, open ground)"},
        {"2. Time test missiles", nullptr, kTiming, "Run (stand on flat, open ground)"},
        {"3. Show or clear RY3NO models", nullptr, kModels, "Run (stand on flat, open ground)"},
        {"4. Show the next lens (A, B, C, off)", nullptr, kLens, "Run (stand on flat, open ground)"},
        {"Line collision", nullptr, kInfoCollision, "Results"},
        {"Test missiles", nullptr, kInfoTiming, "Results"},
        {"RY3NO models", nullptr, kInfoModels, "Results"},
        {"Lens", nullptr, kInfoLens, "Results"},
    };
    if (!mod.developer_menu("RAC3 probe", rows, static_cast<std::uint32_t>(std::size(rows))))
        throw openrac::Error("this OpenRAC has no mod tabs in its menu");
    for (const Action row : {kInfoCollision, kInfoTiming, kInfoModels, kInfoLens}) show(row, "not run");
    write_rows();

    mod.on_tick_boundary([](std::uint32_t) { on_tick_boundary(); });
    mod.on_frame([] { on_frame(); });
    report("probe 0.2.0 loaded: disc %s, CollLine %s, OpenRAC interface 1.%u", disc.c_str(), name,
           static_cast<unsigned>(mod.api().api_minor));
}

}  // namespace

OPENRAC_MOD_CPP("rac3-weapons-probe", "0.2.0", load)
