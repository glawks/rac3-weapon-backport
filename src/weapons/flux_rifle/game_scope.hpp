// SPDX-License-Identifier: GPL-3.0-or-later
// The scope in the running game: the camera's width and how fast it turns, as RAC2's own Pulse Rifle sets them
// (UpdateScopedWeapon in rac2-decomp), and what lies over the level meanwhile.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/effect_picture.hpp"
#include "shared/game_function.hpp"
#include "weapons/flux_rifle/pictures.hpp"
#include "weapons/flux_rifle/scope.hpp"

namespace rac3::flux_rifle {

class GameScope {
public:
    explicit GameScope(const openrac::Mod& mod) : m_mod(mod) {
        // Each disc's names and places, from OpenRAC's release_names.json: cam_set_fov, gfx_update_frame_time_scales and
        // g_zoom_fov_value_a to _d.
        m_widen = find_function<Widen>(mod, "func_0026FF08", "func_0026FF18", "0026FD78");
        m_detail = find_function<Detail>(mod, "func_L00_00368F58", "func_L00_0036A1C0", "L00_0036B8F8");
        m_turning = mod.version() == "pal" ? 0x001B15DC : mod.version() == "ntsc2" ? 0x001B156C : 0x001B15CC;
        if (m_widen == nullptr) mod.error("the Flux Rifle's scope does not zoom: this OpenRAC has no cam_set_fov");
    }

    // The pictures of each Lens. Once, as the weapon is added.
    void use(const std::vector<EffectPicture>& lenses) {
        for (std::size_t i = 0; i < kLenses && i < lenses.size(); ++i) m_images[i] = image(lenses[i], i == 0);
        if (m_images[0] == 0) m_mod.error("the Flux Rifle's scope has no frame: this OpenRAC draws no pictures over the level");
    }

    // Each tick he looks through it.
    void look(const Scope& scope) {
        const openrac::Memory memory = m_mod.memory();
        const openrac::gaddr at = m_mod.relocate_level(0, m_turning);
        if (!m_on) {
            for (std::size_t i = 0; i < m_kept.size(); ++i) m_kept[i] = memory.read<float>(at + static_cast<std::uint32_t>(i) * 4);
            m_on = true;
        }
        if (m_widen != nullptr) m_widen(0, kSpring, scope.across(), 0.02f, 0.2f, 0.0f);
        if (m_detail != nullptr) m_detail(0);
        // He turns more slowly the further it is zoomed in.
        const float slowest[3] = {36.0f * Scope::kDegree * (m_mod.version() == "pal" ? 1.0f / 50.0f : 1.0f / 60.0f), 0.03f, 0.4f};
        for (std::size_t i = 0; i < 3; ++i) {
            memory.write(at + static_cast<std::uint32_t>(i) * 4, (m_kept[i] - slowest[i]) * scope.width() + slowest[i]);
        }
    }

    // Puts all of it back.
    void leave() {
        if (!m_on) return;
        m_on = false;
        const openrac::gaddr at = m_mod.relocate_level(0, m_turning);
        for (std::size_t i = 0; i < m_kept.size(); ++i) m_mod.memory().write(at + static_cast<std::uint32_t>(i) * 4, m_kept[i]);
        if (m_widen != nullptr) m_widen(0, kSpring, Scope::kWidest, 0.005f, 0.2f, 0.0f);
        if (m_detail != nullptr) m_detail(1);
    }
    // The level it was in is gone, and its camera with it.
    void forget() { m_on = false; }

    bool on() const { return m_on; }

    // flux_scope_draw: the picture is a quarter of it. Under the HUD where OpenRAC can.
    void draw(const openrac_overlay& overlay, bool mark) const {
        if (!m_on) return;
        // It stays round on a wide screen: what is left at the sides has the edge's colour.
        const float shape = openrac::overlay_has_images(&overlay) && overlay.aspect > 4.0f / 3.0f ? 4.0f / 3.0f / overlay.aspect : 1.0f;
        const float half = 256.0f * shape;
        for (const float side : {-1.0f, 1.0f}) {
            for (const float end : {-1.0f, 1.0f}) {
                const float y = 224.0f + 224.0f * end;
                piece(overlay, 256.0f + half * side, y, 256.0f, 224.0f, kEdge, 1.0f - kEdge);
                if (shape < 1.0f) piece(overlay, 256.0f + 256.0f * side, y, 256.0f + half * side, 224.0f, kEdge, kEdge);
            }
        }
        if (mark) openrac::overlay_image(&overlay, m_images[1], 256.0f, 224.0f, 32.0f, 32.0f, 0.0f, 0xFF000040);
    }

private:
    using Widen = void (*)(int frames, int mode, float across, float stiffness, float damping, float most);
    using Detail = void (*)(int usual);
    static constexpr int kSpring = 3;
    static constexpr float kEdge = 0.5f / 128.0f;  // half a point of the picture

    // From its outer corner at `x`, `y` to the inner one, the picture going from `u` to `to_u`.
    void piece(const openrac_overlay& overlay, float x, float y, float to_x, float to_y, float u, float to_u) const {
        const float xy[8] = {x, y, to_x, y, x, to_y, to_x, to_y};
        const float uv[8] = {u, kEdge, to_u, kEdge, u, 1.0f - kEdge, to_u, 1.0f - kEdge};
        openrac::overlay_image_quad(&overlay, m_images[0], xy, uv);
    }

    // As an overlay's picture. flux_scope_draw has the scope at 0x50101010 of 0x80808080, covering the level.
    int image(const EffectPicture& p, bool scope) const {
        if (!p.valid()) return 0;
        std::vector<std::uint8_t> rgba;
        rgba.reserve(p.pixels.size() * 4);
        for (const std::uint8_t pixel : p.pixels) {
            const std::uint8_t* const colour = &p.palette[EffectPicture::console_order(pixel) * 4];
            for (int c = 0; c < 3; ++c) rgba.push_back(static_cast<std::uint8_t>(scope ? colour[c] / 8 : colour[c]));
            rgba.push_back(static_cast<std::uint8_t>(std::min(255, colour[3] * 255 / 128 * (scope ? 5 : 8) / 8)));
        }
        return m_mod.overlay_image_create(p.width, p.height, rgba.data());
    }

    const openrac::Mod& m_mod;
    Widen m_widen = nullptr;
    Detail m_detail = nullptr;
    openrac::gaddr m_turning = 0;
    bool m_on = false;
    std::array<float, 4> m_kept{};
    std::array<int, kLenses> m_images{};
};

}  // namespace rac3::flux_rifle
