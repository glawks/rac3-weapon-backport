// SPDX-License-Identifier: GPL-3.0-or-later
// Plays .wav files of the mod's from places in the level.
#pragma once

#include <algorithm>
#include <cstddef>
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
        const float near = std::clamp(1.0f - length(from - ear) / c.range, 0.0f, 1.0f);
        if (near <= 0.0f) return;
        const int last = static_cast<int>(c.ids.size()) - 1;
        // The games' sound library squares the volume.
        mod.sound_play(c.ids[static_cast<std::size_t>(m_random.whole(0, last))], near * near);
    }

private:
    struct Clip {
        std::vector<int> ids;
        float range;
    };
    std::vector<Clip> m_clips;
    Random m_random{7};
};

}  // namespace rac3
