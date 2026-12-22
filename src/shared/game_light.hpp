// SPDX-License-Identifier: GPL-3.0-or-later
// One of RAC2's eight moving lights: part_l00_alloc_effect_slot_2, gfx_free_point_light and
// g_light_table in rac2-decomp. RAC3 has the same eight.
#pragma once

#include <cstdint>

#include "openrac/mod.hpp"

#include "shared/vec.hpp"

namespace rac3 {

class GameLight {
public:
    explicit GameLight(const openrac::Mod& mod) : m_mod(mod) {
        // Each disc's names, from OpenRAC's release_names.json.
        const bool pal = mod.version() == "pal", second = mod.version() == "ntsc2";
        m_take = mod.function<Take>(pal ? "func_L00_002FEAB0" : second ? "func_L00_002FDB60" : "func_L00_002FCF18");
        m_free = mod.function<Free>(pal ? "func_00291D60" : second ? "func_00291CC0" : "func_00291450");
        m_table = pal ? 0x001C6F80 : second ? 0x001C6EC0 : 0x001C6F40;
        if (m_take == nullptr || m_free == nullptr) mod.error("no light at the muzzle: this OpenRAC has no part_l00_alloc_effect_slot_2");
    }

    // For this tick and until it is moved or put out.
    void shine(Vec at, float reach, float red, float green, float blue) {
        if (m_take == nullptr || m_free == nullptr) return;
        const float place[4] = {at.x, at.y, at.z, reach};
        if (m_slot < 0) {
            const openrac::StackFrame room(m_mod, 16);
            m_mod.memory().write(room.address(), place);
            m_slot = m_take(static_cast<int>(room.address()), reach, 0.0f, red, green, blue);
            return;
        }
        const openrac::gaddr light = m_mod.relocate_level(0, m_table) + static_cast<unsigned>(m_slot) * 0x20;
        const float colour[3] = {red, green, blue};
        m_mod.memory().write(light, colour);
        m_mod.memory().write(light + 0x10, place);
    }

    void out() {
        if (m_slot >= 0) m_free(m_slot);
        m_slot = -1;
    }

    // The level it was in is gone, with all its lights.
    void forget() { m_slot = -1; }

private:
    using Take = int (*)(int at, float reach, float w, float red, float green, float blue);
    using Free = void (*)(int slot);

    const openrac::Mod& m_mod;
    Take m_take = nullptr;
    Free m_free = nullptr;
    openrac::gaddr m_table = 0;
    int m_slot = -1;  // below 0 for none
};

}  // namespace rac3
