// SPDX-License-Identifier: GPL-3.0-or-later
// Plays .wav files of the mod's from places in the level.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/random.hpp"
#include "shared/vec.hpp"

namespace rac3 {

class Sounds {
public:
    // One of `files` is played each time. Returns which clip it is for play().
    std::size_t add(const openrac::Mod& mod, const std::vector<std::string>& files, float range) {
        Clip clip{{}, range};
        for (const std::string& file : files) {
            const int id = mod.sound_load(file);
            if (id >= 0) {
                clip.ids.push_back(id);
            } else {
                mod.error("cannot load the sound " + file);
            }
        }
        m_clips.push_back(std::move(clip));
        return m_clips.size() - 1;
    }

    // At `from`, heard at `ear`: quieter with the distance, and nothing out of its range.
    void play(const openrac::Mod& mod, std::size_t clip, Vec from, Vec ear) {
        if (clip >= m_clips.size() || m_clips[clip].ids.empty()) return;
        const Clip& c = m_clips[clip];
        const float loud = volume(c, from, ear);
        if (loud <= 0.0f) return;
        const int last = static_cast<int>(c.ids.size()) - 1;
        mod.sound_play(c.ids[static_cast<std::size_t>(m_random.whole(0, last))], loud);
    }

    // One that goes on until stop(). `voice` is 0 before its first tick: call it each tick to have it as
    // loud as it is from there.
    void hold(const openrac::Mod& mod, std::size_t clip, Vec from, Vec ear, std::uint32_t& voice) const {
        if (clip >= m_clips.size() || m_clips[clip].ids.empty()) return;
        const float loud = volume(m_clips[clip], from, ear);
        if (voice != 0 && mod.sound_set(voice, loud, 1.0f)) return;
        // Out of its range it need not take a voice.
        voice = loud > 0.0f ? mod.sound_play(m_clips[clip].ids.front(), loud, 1.0f, true) : 0;
    }
    static void stop(const openrac::Mod& mod, std::uint32_t& voice) {
        if (voice != 0) mod.sound_stop(voice);
        voice = 0;
    }

private:
    struct Clip {
        std::vector<int> ids;
        float range;
    };
    static float volume(const Clip& c, Vec from, Vec ear) {
        const float near = std::clamp(1.0f - length(from - ear) / c.range, 0.0f, 1.0f);
        return near * near;  // the games' sound library squares it
    }
    std::vector<Clip> m_clips;
    Random m_random{7};
};

}  // namespace rac3
