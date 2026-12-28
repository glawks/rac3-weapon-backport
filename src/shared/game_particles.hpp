// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's own particle routines, which RAC3's come from: the same kinds, numbers and pictures. The
// game moves, fades and draws what they make. Prototypes as rac2-decomp defines them.
#pragma once

#include <cstdint>
#include <string>

#include "openrac/mod.hpp"

#include "shared/camera.hpp"
#include "shared/game_function.hpp"
#include "shared/particles.hpp"

namespace rac3 {

class GameParticles final : public Particles {
public:
    GameParticles(const openrac::Mod& mod, Camera& camera) : m_mod(mod), m_camera(camera) {
        // Each disc's names, from OpenRAC's release_names.json.
        find(m_ember, "func_002C16C0", "func_002C25E0", "002C23B8");         // part_spawn_burst
        find(m_fade, "func_002C65A0", "func_002C74C0", "002C72D0");         // part_spawn_gravity_fade
        find(m_flame, "func_002C7970", "func_002C8890", "002C8718");        // part_spawn_fading_drift
        find(m_flare, "func_002C2210", "func_002C3130", "002C2F20");        // part_spawn_ground_effect
        find(m_streak, "func_L00_00333F90", "func_L00_003352C0", "L00_00336310");  // part_spawn_streak_effect
        find(m_spark, "func_002BCB00", "func_002BDA20", "002BD790");        // part_spawn_spark
        find(m_dome, "func_00308408", "func_00309200", "003096D0");          // part_spawn_shockwave_ring
        find(m_puff, "func_002BDCE8", "func_002BEC08", "002BE9A8");         // SpawnSpinningSparkParticle
        find(m_glare, "func_002C6DD8", "func_002C7CF8", "002C7B18");        // part_spawn_trail_2
        find(m_debris, "func_00308600", "func_003093F8", "003098C8");       // part_spawn_spinning_debris
        // part_spawn_owner_forward: PAL's port has no name for it, and does without.
        if (!pal()) find(m_rising, "func_L00_00341410", "func_L00_00342740", "L00_00341410");
        // g_effect_definitions: for each kind of particle, where the list of its pictures is.
        m_pictures = pal() ? 0x001FE980 : mod.version() == "ntsc2" ? 0x001FE8C0 : 0x001FE940;
    }

    void add(const Ember& e) override {
        if (m_ember == nullptr) return;
        const Room room(*this, e.at, per_tick(e.velocity));
        // PAL's own copy turns the growth, the drag and the spin into its ticks.
        const int p = m_ember(room.at(0), room.at(1), ticks(e.ticks), e.opacity, static_cast<int>(e.colour), e.spin,
                              e.size * kSize, e.growth, e.drag, 0.0f, e.w);
        finish(p, e.picture, e.smoke ? kCover : kAdd);
    }

    void add(const Fade& f) override {
        if (m_fade == nullptr) return;
        const Room room(*this, f.at, {});
        const float gravity = pal() ? f.gravity * 1.44f : f.gravity;
        const int p = m_fade(room.at(0), room.at(1), f.size * kSize, f.size_end * kSize, gravity, ticks(f.ticks),
                             f.colour, 0, f.opacity, f.opacity_end, 0);
        if (!finish(p, f.picture, f.smoke ? kCover : kAdd)) return;
        if (f.angle >= 0) write(p + 0x08, static_cast<std::uint8_t>(f.angle));
        if (f.nearer >= 0) write(p + 0x09, static_cast<std::uint8_t>(0x40 + f.nearer));
    }

    void add(const Flame& f) override {
        if (m_flame == nullptr) return;
        const Room room(*this, f.at, per_tick(f.velocity));
        const float gravity = pal() ? f.gravity * 1.44f : f.gravity;  // RAC3 has 0.00584 for 0.0040556
        // Its routine's list of pictures may be shorter than RAC3's.
        const int kind = f.kind > 1 && !has_picture(kFlying, f.kind) ? 1 : f.kind;
        const int p = m_flame(room.at(0), room.at(1), ticks(f.ticks), static_cast<int>(f.colour), f.spin, f.opacity,
                              f.opacity_end >= 0 ? f.opacity_end : f.opacity, kind, f.size * kSize,
                              f.size_end * kSize, gravity);
        finish(p, f.picture, f.smoke ? kCover : kAdd);
    }

    // RAC2's nearest kind (0x35) swells and fades by the same rule as RAC3's 0x5C. It starts at other
    // angles, and stands where it is told instead of 0.9 nearer to the eye: both are put right here.
    void add(const Flare& f) override {
        if (m_flare == nullptr) return;
        const Room room(*this, f.at, {});
        const int color = f.opacity << 24 | static_cast<int>(f.colour);
        const int p = m_flare(f.size, f.size_end, 0.0f, room.at(0), ticks(f.ticks), color, 2, f.spin, room.at(1), 1);
        if (!finish(p, f.picture, kAdd)) return;
        if (f.angle != Flare::Angle::Any) {
            write<std::uint8_t>(p + 0x08, f.angle == Flare::Angle::First ? 0x40 : 0x5A);
        }
        View view;
        const Vec at = m_camera.view(view) ? f.at + unit(view.eye - f.at, {}) * 0.9f : f.at;
        write(p + 0x10, at);
    }

    void add(const Glint& g) override {
        if (m_flare == nullptr) return;
        const Room room(*this, g.at, per_tick(g.velocity));
        m_flare(g.size, g.size_end, 0.0f, room.at(0), ticks(g.ticks), g.opacity << 24 | static_cast<int>(g.colour),
                g.any_angle ? 2 : 0, g.spin, room.at(1), g.any_angle ? 1 : 0);
    }

    void add(const Puff& f) override {
        if (m_puff == nullptr) return;
        const Room room(*this, f.at, per_tick(f.velocity));
        const int p = m_puff(room.at(0), f.spin, room.at(1), static_cast<int>(f.colour), 0, f.jitter, f.growth_min,
                             f.growth_max, f.size * kSize);
        if (!ours(p)) return;
        const auto life = static_cast<std::int16_t>(ticks(f.ticks));
        write(p + 0x0A, life);
        if (f.angle >= 0) write(p + 0x08, static_cast<std::uint8_t>(f.angle));
        if (f.nearer >= 0) write(p + 0x09, static_cast<std::uint8_t>(0x40 + f.nearer));
        if (f.smoke) write(p + 0x03, kCover);
        write(p + 0x24, static_cast<std::int32_t>(f.life));
        if (f.life == Puff::Life::ComesAndFades) write(p + 0x3C, static_cast<float>(ticks(f.come_ticks)));
        write(p + 0x2A, static_cast<std::uint8_t>(f.opacity));
        write(p + 0x2B, static_cast<std::uint8_t>(life));
    }

    void add(const Glare& g) override {
        if (m_glare == nullptr) return;
        const Room room(*this, g.at, per_tick(g.velocity));
        m_glare(room.at(0), room.at(1), ticks(g.ticks), pal() ? g.gravity * 1.44f : g.gravity);
    }

    void add(const Rising& r) override {
        if (m_rising == nullptr) return;
        // Told where to start, it needs its owner only for where up is.
        const Room room(*this, r.at, r.at);
        const openrac::StackFrame owner(m_mod, 0x100);
        const float place[4] = {r.at.x, r.at.y, r.at.z, 1.0f};
        m_mod.memory().write(owner.address() + 0x10, place);
        m_rising(static_cast<int>(owner.address()), room.at(0), r.smoke ? kCover : kAdd, ticks(r.ticks_min), ticks(r.ticks_max),
                 r.size);
    }

    void add(const Debris& d) override {
        if (m_debris == nullptr) return;
        const Room room(*this, d.at, per_tick(d.velocity));
        m_debris(room.at(0), room.at(1), ticks(d.ticks), 2, 1);
    }

    void add(const Streak& s) override {
        if (m_streak == nullptr) return;
        const Room room(*this, s.head, per_tick(s.velocity));
        const int p = m_streak(room.at(0), room.at(1));
        if (!ours(p)) return;
        write(p + 0x20, s.tail);
        write<float>(p + 0x1C, 0.05f);
        write<float>(p + 0x2C, 0.5f);
        write<float>(p + 0x3C, 2.0f);
        write(p + 0x04, s.colour);
        write(p + 0x0C, s.colour_end);
    }

    void add(const Spark& s) override {
        if (m_spark == nullptr) return;
        const Room room(*this, s.at, per_tick(s.velocity));
        const int p = m_spark(s.size * kSize, room.at(0), room.at(1), static_cast<int>(s.colour), static_cast<int>(s.colour_end),
                              ticks(s.ticks), s.trail ? 1 : 0, -1, -1, 0);
        if (finish(p, s.picture, kAdd)) write<float>(p + 0x2C, pal() ? s.gravity * 1.44f : s.gravity);
    }

    void add(const Dome& d) override {
        if (m_dome == nullptr) return;
        const Room room(*this, d.at, per_tick(d.lift));
        m_dome(0, room.at(0), room.at(1), ticks(d.ticks), d.red, d.green, d.blue, d.opacity, d.scale);
    }

private:
    static constexpr float kSize = 210000.0f;          // a particle's size for one unit
    static constexpr int kSmoke = 0x17, kFlying = 0x61, kKinds = 0x67;  // up to g_spinning_effect_byte's
    static constexpr std::uint8_t kAdd = 0x48, kCover = 0x44;
    static constexpr std::uint32_t kMemory = 0x02000000;  // the console's 32 MB

    // Two vectors where the game's code can read them.
    class Room {
    public:
        Room(const GameParticles& owner, Vec first, Vec second) : m_frame(owner.m_mod, 32) {
            const float values[8] = {first.x, first.y, first.z, 1.0f, second.x, second.y, second.z, 0.0f};
            owner.m_mod.memory().write(m_frame.address(), values);
        }
        int at(int which) const { return static_cast<int>(m_frame.address()) + which * 16; }

    private:
        openrac::StackFrame m_frame;
    };

    bool pal() const { return m_mod.version() == "pal"; }
    int ticks(int of_60) const { return pal() ? (of_60 * 5 + 2) / 6 : of_60; }
    Vec per_tick(Vec a_second) const { return a_second * (pal() ? 1.0f / 50.0f : 1.0f / 60.0f); }

    template <class Function>
    void find(Function& found, const char* ntsc, const char* ntsc2, const char* pal_address) {
        found = find_function<Function>(m_mod, ntsc, ntsc2, pal_address);
        if (found == nullptr) m_mod.error("some effects will be missing: this OpenRAC has no " + std::string(ntsc));
    }

    template <class T>
    void write(int at, T value) const {
        m_mod.memory().write(static_cast<openrac::gaddr>(at), value);
    }
    void write(int at, Vec v) const {
        write(at, v.x);
        write(at + 4, v.y);
        write(at + 8, v.z);
    }

    // False when the game had no room for one more.
    static bool ours(int particle) {
        const auto at = static_cast<std::uint32_t>(particle);
        return at != 0 && at < kMemory - 0x40;
    }

    bool finish(int particle, Picture picture, std::uint8_t blend) const {
        if (!ours(particle)) return false;
        write(particle + 0x03, blend);
        if (picture.kind < 0) return true;
        const auto list = pictures_of(picture.kind);
        if (list != 0 && (picture.known || has_entry(list, picture.entry))) {
            write(particle + 0x02, m_mod.memory().read<std::uint8_t>(list + static_cast<unsigned>(picture.entry)));
        } else if (const auto smoke = pictures_of(kSmoke); smoke != 0 && !picture.known) {
            write(particle + 0x02, m_mod.memory().read<std::uint8_t>(smoke));
        }
        return true;
    }

    bool has_picture(int kind, int entry) const {
        const std::uint32_t list = pictures_of(kind);
        return list != 0 && has_entry(list, entry);
    }

    std::uint32_t pictures_of(int kind) const {
        const auto list = m_mod.memory().read<std::uint32_t>(m_mod.relocate_level(0, m_pictures) + 4u * static_cast<unsigned>(kind));
        return list < kMemory - 0x40 ? list : 0;
    }
    // The lists follow each other, so an entry is this list's own when no other list has begun by it.
    bool has_entry(std::uint32_t list, int entry) const {
        for (int kind = 0; kind < kKinds; ++kind) {
            const std::uint32_t other = pictures_of(kind);
            if (other > list && other <= list + static_cast<unsigned>(entry)) return false;
        }
        return true;
    }

    const openrac::Mod& m_mod;
    Camera& m_camera;
    openrac::gaddr m_pictures = 0;
    // Pointers are addresses in the game's memory.
    int (*m_ember)(int at, int velocity, int life, int alpha, int rgb, int spin, float size, float growth, float drag,
                   float gravity, float w) = nullptr;
    int (*m_fade)(int at, int velocity, float start_size, float end_size, float gravity, int steps, unsigned color,
                  int phase_step, int alpha_start, int alpha_end, int transform_mode) = nullptr;
    int (*m_flame)(int at, int velocity, int lifetime, int color, int spin, int start_alpha, int end_alpha, int kind,
                   float start_size, float end_size, float gravity) = nullptr;
    int (*m_flare)(float start_size, float end_size, float gravity, int at, int life, int color, int mode, int spin,
                   int velocity, int w) = nullptr;
    int (*m_streak)(int at, int velocity) = nullptr;
    int (*m_spark)(float size, int at, int velocity, int color, int end_color, int life, int extra, int texture, int flags,
                   int weight) = nullptr;
    int (*m_dome)(int parent, int at, int lift, int life, int r, int g, int b, int a, float scale) = nullptr;
    int (*m_puff)(int at, int spin, int velocity, int color, int w, float jitter, float min_growth, float max_growth,
                  float size) = nullptr;
    int (*m_glare)(int at, int velocity, int life, float gravity) = nullptr;
    int (*m_rising)(int owner, int at, int blend, int min_life, int max_life, float size) = nullptr;
    int (*m_debris)(int at, int velocity, int life, int mode, int flag) = nullptr;
};

}  // namespace rac3
