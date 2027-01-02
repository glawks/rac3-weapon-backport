// SPDX-License-Identifier: GPL-3.0-or-later
// Draws quads with RAC2's own routine for them, draw_world_quad (rac2-decomp), in pictures of this
// mod's instead of the game's.
//
// The game's pictures are found by its list of this frame's uploads, and OpenRAC copies the one a quad
// names while the routine runs. So for the length of one call this mod's pictures lie in the game's
// memory with a list that names them, and then every byte is put back. They lie where the discs have
// the program's own code, which OpenRAC runs natively and never reads there.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/effect_picture.hpp"
#include "shared/game_function.hpp"
#include "shared/quads.hpp"

namespace rac3 {

class GameQuads {
public:
    explicit GameQuads(const openrac::Mod& mod) : m_mod(mod) {
        // Each disc's names, from OpenRAC's release_names.json.
        m_draw = find_function<Draw>(mod, "func_00280B90", "func_00281540", "00281450");         // draw_world_quad
        m_set_up = find_function<SetUp>(mod, "func_00281DE8", "func_00282798", "002826A8");      // gfx_init_quad_packet_state
        m_to_screen = find_function<ToScreen>(mod, "func_0027C768", "func_0027CDC8", "0027CC50");  // gfx_world_to_screen_unit
        m_setting = find_function<Setting>(mod, "func_002FC560", "func_002FD3F0", "002FD5B8");   // VU1_addGSregister
        const bool second = mod.version() == "ntsc2";
        m_uploads = second ? 0x001B157C : 0x001B15FC;
        m_records = second ? 0x001B92C0 : 0x001B9340;
        if (!ready()) mod.error("some effects will be missing: this OpenRAC has no draw_world_quad");
    }

    bool ready() const { return m_draw != nullptr && m_set_up != nullptr && m_to_screen != nullptr; }

    // The pictures quads name by their place here, once for each weapon. False when they do not fit. One that
    // another weapon has too takes no more room.
    bool use(std::vector<EffectPicture> pictures) {
        const std::size_t known = s_parked.size();
        std::vector<std::size_t> places;
        for (EffectPicture& p : pictures) {
            if (!p.valid()) return forget(known);
            const auto same = std::find_if(s_parked.begin(), s_parked.end(), [&](const Parked& other) {
                return other.picture.width == p.width && other.picture.palette == p.palette && other.picture.pixels == p.pixels;
            });
            places.push_back(static_cast<std::size_t>(same - s_parked.begin()));
            if (same != s_parked.end()) continue;
            // Always in the same place, and each in another: OpenRAC looks at each address once a frame.
            const std::uint32_t at = s_parked.empty() ? kRoom : s_parked.back().end();
            s_parked.push_back({std::move(p), at, at + static_cast<std::uint32_t>(EffectPicture::kPalette)});
            if (s_parked.back().end() > kRoomEnd) return forget(known);
        }
        std::vector<std::size_t> own = places;
        std::sort(own.begin(), own.end());
        own.erase(std::unique(own.begin(), own.end()), own.end());
        if (own.size() > kMostRecords) return forget(known);
        m_places = std::move(places), m_own = std::move(own);
        return true;
    }

    // Once a level: the game loads its own again.
    void restart() { m_known = false; }

    Uv on_screen(Vec at) const {
        const openrac::StackFrame room(m_mod, 32);
        const float place[4] = {at.x, at.y, at.z, 1.0f};
        m_mod.memory().write(room.address(), place);
        const int from = static_cast<int>(room.address());
        m_to_screen(from, from + 16, from + 20);
        return {m_mod.memory().read<float>(room.address() + 16), m_mod.memory().read<float>(room.address() + 20)};
    }

    // Notes where the camera has the corners whose places on the screen are in `quads`, just made. The
    // game moves the camera once more before it draws them, and draw() has those places follow.
    void seen(const Quads& quads) {
        m_seen.clear();
        if (!ready()) return;
        for (const Quad& q : quads) {
            if (q.picture >= 0) continue;
            for (const Quad::Corner& c : q.corners) m_seen.push_back(on_screen(c.at));
        }
    }

    // In their order. Only while the game draws its effects (draw_time.hpp).
    void draw(const Quads& quads) {
        if (!ready() || quads.empty() || m_own.empty() || !look()) return;
        std::uint8_t* const memory = m_mod.api().memory;
        const std::uint32_t uploads = m_mod.relocate(m_uploads), records = m_mod.relocate(m_records);
        const auto list = static_cast<std::uint32_t>(m_own.size() * sizeof(Record));
        if (uploads >= kMemory - 4 || records >= kMemory - list) return;

        std::deque<Kept> kept;
        kept.emplace_back(memory, uploads, 4);
        kept.emplace_back(memory, records, list);
        for (std::size_t n = 0; n < m_own.size(); ++n) {
            const std::size_t i = m_own[n];
            const Parked& p = s_parked[i];
            kept.emplace_back(memory, p.palette, p.end() - p.palette);
            std::memcpy(memory + p.palette, p.picture.palette.data(), p.picture.palette.size());
            std::memcpy(memory + p.pixels, p.picture.pixels.data(), p.picture.pixels.size());
            Record r{};
            r.palette = p.palette, r.pixels = p.pixels;
            r.palette_block = palette_block(i), r.pixel_block = pixel_block(i);
            r.width = shift(p.picture.width), r.height = shift(p.picture.height);
            std::memcpy(memory + records + n * sizeof r, &r, sizeof r);
        }
        const auto many = static_cast<std::int32_t>(m_own.size());
        std::memcpy(memory + uploads, &many, sizeof many);

        const openrac::StackFrame frame(m_mod, sizeof(Packet));
        std::size_t next = 0;
        for (const Quad& q : quads) {
            Packet p{};
            const bool behind = q.picture < 0;
            for (std::size_t i = 0; i < 4; ++i) {
                const Quad::Corner& c = q.corners[i];
                p.corner[i][0] = c.at.x, p.corner[i][1] = c.at.y, p.corner[i][2] = c.at.z, p.corner[i][3] = 1.0f;
                p.colour[i] = c.colour;
                p.uv[i][0] = c.uv.u, p.uv[i][1] = c.uv.v;
                if (!behind || next >= m_seen.size()) continue;
                const Uv then = m_seen[next++], now = on_screen(c.at);
                const float right = now.u - then.u, down = now.v - then.v;
                // More than this is a cut, or a corner beside the camera.
                if (std::abs(right) < 0.25f && std::abs(down) < 0.25f) p.uv[i][0] += right, p.uv[i][1] += down;
            }
            if (!behind && static_cast<std::size_t>(q.picture) >= m_places.size()) continue;
            p.clamp = behind ? 5 : 0;
            p.tex0 = behind ? kFrameCopy : name(m_places[static_cast<std::size_t>(q.picture)]);
            p.tex1 = kSmooth;
            p.alpha = q.blend == Quad::Blend::Cover ? kCover : q.blend == Quad::Blend::Add ? kAdd : m_third;
            const bool open = !q.hides && m_setting != nullptr;
            if (!q.hides && !open) {
                for (std::uint32_t& c : p.colour) c = (c & 0xFFFFFF) | std::min(c >> 24, kMostOpen) << 24;
            }
            m_mod.memory().write(frame.address(), p);
            // As the game's own weapons do it, which also put the usual test back.
            if (open) m_setting(kTest, kNoDepth);
            m_draw(static_cast<int>(frame.address()), 0, 0);
            if (open) m_setting(kTest, kUsualTest);
        }
    }

private:
    using Draw = void (*)(int packet, int matrix, int);
    using SetUp = void (*)(int packet, int picture, int blend, int opacity);
    using ToScreen = void (*)(int point, int x, int y);
    using Setting = void (*)(unsigned name, unsigned long long word);

    static constexpr std::uint32_t kMemory = 0x02000000;                     // the console's 32 MB
    static constexpr std::uint32_t kRoom = 0x00300000, kRoomEnd = 0x00340000;  // code in every level of each disc
    static constexpr std::size_t kMostRecords = 64;
    static constexpr std::uint64_t kCover = 0x8000000044, kAdd = 0x8000000048;
    // The console's TEST: the usual one writes the depth from 0x60 of opacity on, the other never.
    static constexpr unsigned kTest = 0x47;
    static constexpr unsigned long long kUsualTest = 0x5360B, kNoDepth = 0x53001;
    static constexpr std::uint32_t kMostOpen = 0x5F;
    static constexpr std::uint64_t kSmooth = 0xFF9000000260;    // as gfx_init_quad_packet_state has it
    static constexpr std::uint64_t kFrameCopy = 0x620210000;    // GetEffectTextureDescriptor(-1)'s, but for the block

    struct Parked {
        EffectPicture picture;
        std::uint32_t palette, pixels;  // addresses
        std::uint32_t end() const { return (pixels + static_cast<std::uint32_t>(picture.pixels.size()) + 15) & ~15u; }
    };
    // The game's note of one upload.
    struct Record {
        std::uint32_t palette;
        std::uint16_t zero, palette_block;
        std::uint32_t pixels;
        std::uint8_t width, height;  // powers of 2
        std::uint16_t pixel_block;
    };
    static_assert(sizeof(Record) == 16);
    struct Packet {
        float corner[4][4];
        std::uint32_t colour[4];
        float uv[4][2];
        std::uint64_t clamp, tex0, tex1, alpha;
    };
    static_assert(sizeof(Packet) == 0x90);

    // Takes back what use() has parked since there were `known`.
    static bool forget(std::size_t known) {
        s_parked.erase(s_parked.begin() + static_cast<std::ptrdiff_t>(known), s_parked.end());
        return false;
    }

    // Bytes of the game's memory that are put back at the end.
    class Kept {
    public:
        Kept(std::uint8_t* memory, std::uint32_t at, std::uint32_t size) : m_at(memory + at), m_was(m_at, m_at + size) {}
        ~Kept() { std::memcpy(m_at, m_was.data(), m_was.size()); }
        Kept(const Kept&) = delete;
        Kept& operator=(const Kept&) = delete;

    private:
        std::uint8_t* m_at;
        std::vector<std::uint8_t> m_was;
    };

    static std::uint8_t shift(int side) {
        std::uint8_t n = 0;
        while (1 << n < side) ++n;
        return n;
    }

    // Asks the game once a level how its glow 11 is drawn: with that, which blocks its pictures go
    // through, and its blend 3.
    bool look() {
        if (m_known) return m_block != 0;
        m_known = true;
        const openrac::StackFrame frame(m_mod, sizeof(Packet));
        m_mod.memory().write(frame.address(), Packet{});
        m_set_up(static_cast<int>(frame.address()), 11, 3, 0x80);
        const auto p = m_mod.memory().read<Packet>(frame.address());
        m_block = static_cast<std::uint32_t>(p.tex0 & 0x3FFF), m_palette_block = static_cast<std::uint32_t>(p.tex0 >> 37 & 0x3FFF);
        // OpenRAC keeps no opacity of the picture so far, so a blend by that is plain light instead.
        m_third = p.alpha == 0 || (p.alpha >> 4 & 3) == 1 ? kAdd : p.alpha;
        if (m_block == 0) m_mod.error("some effects will be missing in this level: the game has no picture of its glow");
        return m_block != 0;
    }

    // Blocks of the console's picture memory between the game's own, which are all even: only OpenRAC's
    // way to tell pictures apart.
    std::uint16_t pixel_block(std::size_t i) const { return static_cast<std::uint16_t>((m_block & ~1u) + 1 + i * 4) & 0x3FFF; }
    std::uint16_t palette_block(std::size_t i) const { return static_cast<std::uint16_t>((m_palette_block & ~1u) + 1 + i * 4) & 0x3FFF; }

    std::uint64_t name(std::size_t i) const {
        const EffectPicture& p = s_parked[i].picture;
        return static_cast<std::uint64_t>(pixel_block(i)) | static_cast<std::uint64_t>(std::max(1, p.width / 64)) << 14 |
               std::uint64_t{0x13} << 20 | static_cast<std::uint64_t>(shift(p.width)) << 26 |
               static_cast<std::uint64_t>(shift(p.height)) << 30 | std::uint64_t{1} << 34 |
               static_cast<std::uint64_t>(palette_block(i)) << 37 | std::uint64_t{1} << 63;
    }

    const openrac::Mod& m_mod;
    Draw m_draw = nullptr;
    SetUp m_set_up = nullptr;
    ToScreen m_to_screen = nullptr;
    Setting m_setting = nullptr;
    openrac::gaddr m_uploads = 0, m_records = 0;
    std::vector<std::size_t> m_places;  // of each of its pictures, among all weapons'
    std::vector<std::size_t> m_own;     // the same, each once
    std::vector<Uv> m_seen;  // of each corner of the quads that show the level behind them
    static inline std::vector<Parked> s_parked;  // all weapons', each picture once
    bool m_known = false;
    std::uint32_t m_block = 0, m_palette_block = 0;
    std::uint64_t m_third = kAdd;
};

}  // namespace rac3
