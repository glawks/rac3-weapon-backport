// SPDX-License-Identifier: GPL-3.0-or-later
// Enemies that fade away: how long, what the game is told, and the flames and dust they leave.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "shared/enemy_fades.hpp"
#include "weapons/ry3no/deaths.hpp"

using namespace rac3;

namespace {
struct Game final : FadingEnemies {
    std::string told;  // h(old), f(inish), s(ettle)
    int tints = 0;
    float left = 2.0f;
    bool here = true, able = true;
    bool hold(Target) override {
        if (able) told += 'h';
        return able;
    }
    bool held(Target) override { return here; }
    void tint(Target, std::uint32_t, float l) override {
        CHECK(l <= left);
        left = l;
        ++tints;
    }
    void finish(Target) override { told += 'f'; }
    void settle(Target) override { told += 's'; }
};

struct Seen final : Particles {
    std::vector<Fade> fades;
    std::vector<Flame> flames;
    void add(const Ember&) override {}
    void add(const Fade& f) override { fades.push_back(f); }
    void add(const Flame& f) override { flames.push_back(f); }
    void add(const Flare&) override {}
    void add(const Streak&) override {}
    void add(const Dome&) override {}
};

Fading enemy(int slot, int kind, std::size_t shapes) {
    Fading f;
    f.enemy = {slot, 7};
    f.kind = kind;
    f.place = {100, 100, 50};
    f.body.limbs.assign(shapes, Limb{{100, 100, 51}, {100, 100, 52}, 0.5f, false});
    return f;
}
bool near(float a, float b) { return std::fabs(a - b) < 1e-3f; }
const auto kGround = [](Vec) { return 50.0f; };
}  // namespace

int main() {
    CHECK(mixed(0x1515FF, 0x808080, 1.0f) == 0x808080 && mixed(0x1515FF, 0x808080, 0.0f) == 0x1515FF);
    CHECK(mixed(0x000000, 0x204060, 0.5f) == 0x102030);
    CHECK(fading_opacity(1.0f) == 96 && fading_opacity(0.0f) == 0);

    for (const int rate : {50, 60}) {
        const float second = 1.0f / static_cast<float>(rate);
        Game game;
        EnemyFades fades(game);
        CHECK(fades.start(enemy(3, ry3no::kBurn, 1)) && fades.has({3, 7}) && !fades.has({3, 8}));
        CHECK(!fades.start(enemy(3, ry3no::kDust, 1)));  // once is enough
        for (int i = 0; i < rate - 1; ++i) fades.tick(second);
        CHECK(game.told == "h" && fades.all().size() == 1);
        fades.tick(second);
        CHECK(game.told == "hf" && fades.all().empty() && game.tints == rate && game.left == 0.0f);
        for (int i = 0; i < 10; ++i) fades.tick(second);
        CHECK(game.told == "hfs");
    }
    {
        Game game;
        EnemyFades fades(game);
        game.able = false;
        CHECK(!fades.start(enemy(1, 0, 1)) && fades.all().empty());
        game.able = true;
        for (int i = 0; i < 70; ++i) CHECK(fades.start(enemy(i, 0, 1)) == (i < 64));
        fades.tick(1.0f / 60.0f);
        game.here = false;  // the level took them back
        fades.tick(1.0f / 60.0f);
        CHECK(fades.all().empty() && game.told.find('f') == std::string::npos);
        game.here = true;
        CHECK(fades.start(enemy(1, 0, 1)));
        fades.clear();
        fades.tick(1.0f / 60.0f);
        CHECK(fades.all().empty() && game.told.find('f') == std::string::npos);
    }
    // V2 to V4: a flame and its glow for each shape, each tick.
    {
        Seen seen;
        ry3no::Deaths deaths(seen);
        std::vector<Fading> all = {enemy(1, ry3no::kBurn, 3)};
        deaths.tick(1.0f / 60.0f, all, {90, 100, 52}, kGround);
        CHECK(seen.flames.size() == 6 && seen.fades.empty());
        const Flame &flame = seen.flames[0], &glow = seen.flames[1];
        CHECK(flame.colour == 0xA0A0FF && flame.kind == 1 && flame.opacity == 0x7F && flame.gravity < 0.0f);
        CHECK(flame.size >= 0.35f && flame.size <= 0.5f && near(glow.size, flame.size * 6.0f));
        CHECK(glow.colour == 0x1515FF && glow.kind == 0 && glow.opacity == 0x30 && glow.spin == flame.spin * -2);
        CHECK(flame.ticks >= 10 && flame.ticks <= 15 && length(flame.velocity) == 0.0f);
        deaths.tick(1.0f / 60.0f, all, {300, 100, 52}, kGround);  // too far to see
        CHECK(seen.flames.size() == 6);
        CHECK(flame.at.z >= 50.8f && flame.at.z <= 52.2f && std::fabs(flame.at.x - 100.0f) <= 0.2f);
        // One without limbs: up to 16 small ones where its body is, that sink.
        all[0].body.limbs.clear();
        all[0].body.points = {{101, 102, 53}};
        seen.flames.clear();
        deaths.tick(1.0f / 60.0f, all, {90, 100, 52}, kGround);
        CHECK(seen.flames.size() >= 4 && seen.flames.size() <= 32 && seen.flames[0].at.x == 101.0f && seen.flames[0].gravity > 0.0f);
        CHECK(seen.flames[0].size <= 0.1f && seen.flames[0].size >= 0.06f && seen.flames[0].ticks >= 30);
        all[0].body.points.clear();  // nothing known of it: about its middle
        deaths.tick(1.0f / 60.0f, all, {90, 100, 52}, kGround);
        CHECK(length(seen.flames.back().at - Vec{100, 100, 50.5f}) <= 0.401f);
        // They last longer, and still keep to the room.
        for (int i = 0; i < 200; ++i) deaths.tick(1.0f / 60.0f, all, {90, 100, 52}, kGround);
        CHECK(seen.flames.size() > 200 * 10 && seen.flames.size() < 200 * 20);
        deaths.clear();
        // A crowd shares what there is room for.
        seen.flames.clear();
        all.clear();
        for (int i = 0; i < 40; ++i) all.push_back(enemy(i, ry3no::kBurn, 10));
        for (int i = 0; i < 15; ++i) deaths.tick(1.0f / 60.0f, all, {90, 100, 52}, kGround);
        CHECK(seen.flames.size() > 300 && seen.flames.size() <= ry3no::Deaths::kMostFlames);
    }
    // V5: five flakes a shape in each tick of the first tenth of a second.
    for (const int rate : {50, 60}) {
        const float second = 1.0f / static_cast<float>(rate);
        Seen seen;
        ry3no::Deaths deaths(seen);
        std::vector<Fading> all = {enemy(1, ry3no::kDust, 2)};
        int ticks = 0;
        for (float left = 1.0f - second; left > 0.0f; left -= second) {
            all[0].left = left;
            deaths.tick(second, all, {90, 100, 52}, kGround);
            if (left >= 0.9f) ++ticks;
            if (left >= 0.9f) CHECK(static_cast<int>(deaths.ash()) == ticks * 10);
        }
        CHECK(ticks == rate / 10 || ticks == rate / 10 - 1);
        CHECK(seen.flames.empty());
        const std::size_t flakes = deaths.ash();
        all.clear();
        int after = 0;
        for (; deaths.ash() > 0 && after < 20 * rate; ++after) deaths.tick(second, all, {}, kGround);
        // 1.7 to 2 seconds in the air, 5 to fall and lie, 2.5 to fade.
        CHECK(after > 7 * rate && after < 9 * rate);
        CHECK(seen.fades.size() == flakes * 7);
        int fell = 0, faded = 0;
        for (const Fade& f : seen.fades) {
            CHECK(f.smoke && f.ticks > 0 && f.angle >= 0 && f.angle < 255 && f.size >= 0.35f && f.size == f.size_end);
            CHECK(f.colour >= 0x232323 && f.colour <= 0x373737);
            if (f.gravity > 0.0f) {
                // It ends at the ground.
                const auto n = static_cast<float>(f.ticks);
                const float end = f.at.z - f.gravity * n * (n - 1.0f) * 0.5f;
                CHECK(end <= 50.0f && end > 49.8f);
                ++fell;
            }
            if (f.opacity_end == 0) {
                CHECK(f.at.z == 50.0f);
                ++faded;
            }
        }
        CHECK(fell == static_cast<int>(flakes) && faded == fell);
        CHECK(seen.flames.size() > flakes / 5 && seen.flames.size() < flakes);  // half of them puff
        CHECK(seen.flames[0].opacity_end == 0 && near(length(seen.flames[0].velocity), 2.0f));
    }
    {
        // A crowd shares the room, the last as well as the first.
        Seen seen;
        ry3no::Deaths deaths(seen);
        std::vector<Fading> all;
        for (int i = 0; i < 20; ++i) {
            all.push_back(enemy(i, ry3no::kDust, 10));
            for (Limb& s : all.back().body.limbs) s.radius = 1.0f + static_cast<float>(i);
        }
        for (int i = 1; i <= 6; ++i) {
            for (Fading& f : all) f.left = 1.0f - static_cast<float>(i) / 60.0f + 1e-4f;
            deaths.tick(1.0f / 60.0f, all, {}, kGround);
        }
        CHECK(deaths.ash() > 450 && deaths.ash() <= ry3no::Deaths::kMostAsh);
        const auto last = std::count_if(seen.fades.begin(), seen.fades.end(), [](const Fade& f) { return f.size > 20.0f * 0.7f; });
        CHECK(last > 10);
        // One more, a little later, gets some of what is left.
        const std::size_t before = deaths.ash();
        all = {enemy(50, ry3no::kDust, 15)};
        for (int i = 1; i <= 6; ++i) {
            all[0].left = 1.0f - static_cast<float>(i) / 60.0f + 1e-4f;
            deaths.tick(1.0f / 60.0f, all, {}, kGround);
        }
        CHECK(deaths.ash() > before + 100);
        // A ball: anywhere in it. One without limbs: small flakes.
        deaths.clear();
        CHECK(deaths.ash() == 0);
        seen.fades.clear();
        all[0].left = 0.95f;
        all[0].body.limbs.assign(20, Limb{{100, 100, 55}, {}, 0.5f, true});
        deaths.tick(1.0f / 60.0f, all, {}, kGround);
        CHECK(!seen.fades.empty());
        for (const Fade& f : seen.fades) CHECK(length(f.at - Vec{100, 100, 55}) <= 0.501f);
        deaths.clear();
        seen.fades.clear();
        all[0].body.limbs.clear();
        deaths.tick(1.0f / 60.0f, all, {}, kGround);
        CHECK(deaths.ash() == 16);
        for (const Fade& f : seen.fades) CHECK(f.size <= 0.1f);
        deaths.clear();
        // No ground: they stop falling after five seconds.
        all.resize(1);
        seen.fades.clear();
        deaths.tick(1.0f / 60.0f, all, {}, [](Vec) { return -1000.0f; });
        all.clear();
        for (int i = 0; i < 700; ++i) deaths.tick(1.0f / 60.0f, all, {}, kGround);
        CHECK(deaths.ash() == 0 && seen.flames.empty());
    }
    return report();
}
