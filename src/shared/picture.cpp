// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/picture.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>

#include "shared/gltf.hpp"

namespace rac3 {

namespace fs = std::filesystem;

namespace {
[[noreturn]] void fail(const std::string& what) { throw std::runtime_error(what); }

// "Deflate" (RFC 1951), as a .png is packed.
class Inflate {
public:
    Inflate(const Bytes& data, std::size_t from) : m_data(data), m_at(from) {}

    Bytes all(std::size_t most) {
        m_most = most;
        for (bool last = false; !last;) {
            last = bits(1) != 0;
            switch (bits(2)) {
                case 0: stored(); break;
                case 1: fixed(); break;
                case 2: dynamic(); break;
                default: fail("a picture packed in an unknown way");
            }
        }
        return std::move(m_out);
    }

private:
    // How many codes there are of each length, and what they stand for in order.
    struct Codes {
        std::array<std::uint16_t, 16> count{};
        std::vector<std::uint16_t> symbols;
    };

    unsigned bits(int count) {
        while (m_held < count) {
            if (m_at >= m_data.size()) fail("a picture that ends too early");
            m_bits |= static_cast<std::uint32_t>(m_data[m_at++]) << m_held;
            m_held += 8;
        }
        const unsigned value = m_bits & ((1u << count) - 1);
        m_bits >>= count;
        m_held -= count;
        return value;
    }

    static Codes codes(const std::uint8_t* lengths, std::size_t size) {
        Codes c;
        for (std::size_t i = 0; i < size; ++i) ++c.count[lengths[i]];
        c.count[0] = 0;
        for (std::uint8_t length = 1; length < 16; ++length) {
            for (std::size_t i = 0; i < size; ++i) {
                if (lengths[i] == length) c.symbols.push_back(static_cast<std::uint16_t>(i));
            }
        }
        return c;
    }

    std::size_t symbol(const Codes& c) {
        int code = 0, first = 0, index = 0;
        for (std::size_t length = 1; length < 16; ++length) {
            code |= static_cast<int>(bits(1));
            const int count = c.count[length];
            if (code - first < count) return c.symbols[static_cast<std::size_t>(index + code - first)];
            index += count;
            first = (first + count) << 1;
            code <<= 1;
        }
        fail("a picture with an unknown code");
    }

    void add(std::uint8_t byte) {
        if (m_out.size() >= m_most) fail("a picture larger than it says");
        m_out.push_back(byte);
    }

    void stored() {
        m_bits = 0, m_held = 0;
        const unsigned size = bits(16), check = bits(16);
        if (size != (~check & 0xFFFF)) fail("a picture packed wrongly");
        for (unsigned i = 0; i < size; ++i) add(static_cast<std::uint8_t>(bits(8)));
    }

    void fixed() {
        std::array<std::uint8_t, 288> lengths;
        for (std::size_t i = 0; i < lengths.size(); ++i) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
        std::array<std::uint8_t, 30> backs;
        backs.fill(5);
        block(codes(lengths.data(), lengths.size()), codes(backs.data(), backs.size()));
    }

    void dynamic() {
        static constexpr std::uint8_t kOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        const std::size_t literals = bits(5) + 257, backs = bits(5) + 1, given = bits(4) + 4;
        std::array<std::uint8_t, 19> small{};
        for (std::size_t i = 0; i < given; ++i) small[kOrder[i]] = static_cast<std::uint8_t>(bits(3));
        const Codes lengths_of = codes(small.data(), small.size());
        std::vector<std::uint8_t> lengths;
        while (lengths.size() < literals + backs) {
            const std::size_t s = symbol(lengths_of);
            if (s < 16) {
                lengths.push_back(static_cast<std::uint8_t>(s));
                continue;
            }
            if (s == 16 && lengths.empty()) fail("a picture packed wrongly");
            const std::uint8_t again = s == 16 ? lengths.back() : 0;
            lengths.insert(lengths.end(), s == 16 ? 3 + bits(2) : s == 17 ? 3 + bits(3) : 11 + bits(7), again);
        }
        if (lengths.size() != literals + backs) fail("a picture packed wrongly");
        block(codes(lengths.data(), literals), codes(lengths.data() + literals, backs));
    }

    void block(const Codes& literals, const Codes& backs) {
        for (;;) {
            const std::size_t s = symbol(literals);
            if (s < 256) {
                add(static_cast<std::uint8_t>(s));
                continue;
            }
            if (s == 256) return;
            if (s > 285) fail("a picture with an unknown code");
            // Each group of four lengths, and of two distances, takes one bit more.
            std::size_t length = s - 254;
            if (s == 285) {
                length = 258;
            } else if (s >= 265) {
                const std::size_t extra = (s - 261) / 4;
                length = ((4 + (s - 261) % 4) << extra) + 3 + bits(static_cast<int>(extra));
            }
            const std::size_t d = symbol(backs);
            if (d > 29) fail("a picture with an unknown code");
            std::size_t back = d + 1;
            if (d >= 4) {
                const std::size_t extra = d / 2 - 1;
                back = ((2 + d % 2) << extra) + 1 + bits(static_cast<int>(extra));
            }
            if (back > m_out.size()) fail("a picture packed wrongly");
            for (; length > 0; --length) add(m_out[m_out.size() - back]);
        }
    }

    const Bytes& m_data;
    std::size_t m_at, m_most = 0;
    std::uint32_t m_bits = 0;
    int m_held = 0;
    Bytes m_out;
};

std::uint8_t paeth(int left, int above, int corner) {
    const int guess = left + above - corner;
    const int a = std::abs(guess - left), b = std::abs(guess - above), c = std::abs(guess - corner);
    return static_cast<std::uint8_t>(a <= b && a <= c ? left : b <= c ? above : corner);
}
}  // namespace

Picture read_png(const Bytes& file) {
    static constexpr std::uint8_t kStart[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    if (file.size() < 33 || std::memcmp(file.data(), kStart, 8) != 0) fail("a picture is no .png");
    const auto big = [&](std::size_t at) {
        return static_cast<std::size_t>(file[at]) << 24 | static_cast<std::size_t>(file[at + 1]) << 16 |
               static_cast<std::size_t>(file[at + 2]) << 8 | file[at + 3];
    };
    Picture p;
    p.width = big(16), p.height = big(20);
    const int kind = file[25];
    const std::size_t channels = kind == 6 ? 4 : kind == 2 ? 3 : kind == 3 ? 1 : 0;
    if (p.width == 0 || p.height == 0 || p.width > 4096 || p.height > 4096 || file[24] != 8 || channels == 0 || file[28] != 0) {
        fail("a picture of another kind");
    }
    Bytes palette, clear, packed;
    for (std::size_t at = 8; at + 12 <= file.size();) {
        const std::size_t size = big(at), data = at + 8;
        if (size > file.size() - at - 12) fail("a picture that ends too early");
        const std::string name(file.begin() + static_cast<std::ptrdiff_t>(at + 4), file.begin() + static_cast<std::ptrdiff_t>(data));
        Bytes* const into = name == "PLTE" ? &palette : name == "tRNS" ? &clear : name == "IDAT" ? &packed : nullptr;
        if (into != nullptr) {
            into->insert(into->end(), file.begin() + static_cast<std::ptrdiff_t>(data), file.begin() + static_cast<std::ptrdiff_t>(data + size));
        }
        at = data + size + 4;
    }
    const std::size_t side = p.width * channels;
    Bytes rows = Inflate(packed, 2).all((side + 1) * p.height);
    if (rows.size() != (side + 1) * p.height) fail("a picture that ends too early");
    p.rgba.reserve(p.width * p.height * 4);
    for (std::size_t y = 0; y < p.height; ++y) {
        std::uint8_t* const row = rows.data() + y * (side + 1) + 1;
        const std::uint8_t* const last = y > 0 ? row - (side + 1) : nullptr;
        for (std::size_t x = 0; x < side; ++x) {
            const int left = x >= channels ? row[x - channels] : 0, above = last != nullptr ? last[x] : 0;
            const int corner = last != nullptr && x >= channels ? last[x - channels] : 0;
            switch (row[-1]) {
                case 0: break;
                case 1: row[x] = static_cast<std::uint8_t>(row[x] + left); break;
                case 2: row[x] = static_cast<std::uint8_t>(row[x] + above); break;
                case 3: row[x] = static_cast<std::uint8_t>(row[x] + (left + above) / 2); break;
                case 4: row[x] = static_cast<std::uint8_t>(row[x] + paeth(left, above, corner)); break;
                default: fail("a picture packed wrongly");
            }
        }
        for (std::size_t x = 0; x < p.width; ++x) {
            if (kind != 3) {
                for (std::size_t c = 0; c < 4; ++c) p.rgba.push_back(c < channels ? row[x * channels + c] : 255);
                continue;
            }
            const std::size_t colour = row[x];
            if (colour * 3 + 2 >= palette.size()) fail("a picture with an unknown colour");
            for (std::size_t c = 0; c < 3; ++c) p.rgba.push_back(palette[colour * 3 + c]);
            p.rgba.push_back(colour < clear.size() ? clear[colour] : 255);
        }
    }
    return p;
}

Picture draw_model(const fs::path& file, const Pose& pose, std::size_t width, std::size_t height) {
    constexpr std::size_t kFine = 2;  // points across a pixel
    constexpr float kFill = 0.92f;    // of the picture
    const std::vector<Face> faces = Model(read_file(file)).faces();
    if (faces.empty()) fail("a model with nothing to draw");
    const Vec ahead = cross(pose.right, pose.up);  // towards whoever looks
    const Vec light = unit(pose.up * 0.8f + ahead * 0.6f - pose.right * 0.35f);

    Vec low{1e9f, 1e9f, 1e9f}, high{-1e9f, -1e9f, -1e9f};
    const auto turned = [&](Vec v) { return Vec{dot(v, pose.right), dot(v, pose.up), dot(v, ahead)}; };
    for (const Face& f : faces) {
        for (const Face::Corner& c : f.corners) {
            const Vec v = turned(c.place);
            low = {std::min(low.x, v.x), std::min(low.y, v.y), 0.0f};
            high = {std::max(high.x, v.x), std::max(high.y, v.y), 0.0f};
        }
    }
    const std::size_t w = width * kFine, h = height * kFine;
    const float scale = kFill * std::min(static_cast<float>(w) / std::max(high.x - low.x, 1e-6f),
                                         static_cast<float>(h) / std::max(high.y - low.y, 1e-6f));
    const auto placed = [&](Vec v) {
        v = turned(v);
        return Vec{static_cast<float>(w) / 2 + (v.x - (low.x + high.x) / 2) * scale,
                   static_cast<float>(h) / 2 - (v.y - (low.y + high.y) / 2) * scale, v.z};
    };

    std::vector<float> depth(w * h, -std::numeric_limits<float>::infinity());
    Bytes fine(w * h * 4, 0);
    std::map<std::string, Picture> pictures;
    for (const Face& f : faces) {
        if (pictures.count(f.picture) == 0) pictures[f.picture] = read_png(read_file(file.parent_path() / fs::u8path(f.picture)));
        const Picture& skin = pictures[f.picture];
        const Vec a = placed(f.corners[0].place), b = placed(f.corners[1].place), c = placed(f.corners[2].place);
        const float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
        if (std::fabs(area) < 1e-6f) continue;
        // Both sides are drawn, as in the game, so whichever is seen is the one in the light.
        Vec normal = unit(cross(f.corners[1].place - f.corners[0].place, f.corners[2].place - f.corners[0].place));
        if (dot(normal, ahead) < 0.0f) normal = normal * -1.0f;
        const float shade = f.glows ? f.brightness : 0.55f + 0.95f * std::max(dot(normal, light), 0.0f);
        const auto first = [](float v) { return static_cast<std::size_t>(std::max(v, 0.0f)); };
        const std::size_t x0 = first(std::min({a.x, b.x, c.x})), y0 = first(std::min({a.y, b.y, c.y}));
        const std::size_t x1 = std::min(w - 1, first(std::max({a.x, b.x, c.x}))), y1 = std::min(h - 1, first(std::max({a.y, b.y, c.y})));
        for (std::size_t y = y0; y <= y1; ++y) {
            for (std::size_t x = x0; x <= x1; ++x) {
                const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f;
                const float of_b = ((px - a.x) * (c.y - a.y) - (c.x - a.x) * (py - a.y)) / area;
                const float of_c = ((b.x - a.x) * (py - a.y) - (px - a.x) * (b.y - a.y)) / area;
                const float of_a = 1.0f - of_b - of_c;
                if (of_a < 0.0f || of_b < 0.0f || of_c < 0.0f) continue;
                const float z = of_a * a.z + of_b * b.z + of_c * c.z;
                if (z <= depth[y * w + x]) continue;
                const auto texel = [&](std::size_t axis, std::size_t size) {
                    const float at = of_a * f.corners[0].uv[axis] + of_b * f.corners[1].uv[axis] + of_c * f.corners[2].uv[axis];
                    return std::min(static_cast<std::size_t>((at - std::floor(at)) * static_cast<float>(size)), size - 1);
                };
                const std::uint8_t* colour = &skin.rgba[(texel(1, skin.height) * skin.width + texel(0, skin.width)) * 4];
                if (colour[3] < 16) continue;
                depth[y * w + x] = z;
                std::uint8_t* const to = &fine[(y * w + x) * 4];
                for (std::size_t k = 0; k < 3; ++k) to[k] = static_cast<std::uint8_t>(std::min(static_cast<float>(colour[k]) * shade, 255.0f));
                to[3] = 255;
            }
        }
    }

    Picture out{width, height, {}};
    out.rgba.reserve(width * height * 4);
    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            std::array<unsigned, 4> sum{};
            for (std::size_t i = 0; i < kFine * kFine; ++i) {
                const std::uint8_t* from = &fine[((y * kFine + i / kFine) * w + x * kFine + i % kFine) * 4];
                for (std::size_t c = 0; c < 3; ++c) sum[c] += from[3] != 0 ? from[c] : 0u;
                sum[3] += from[3] / 255u;
            }
            for (std::size_t c = 0; c < 3; ++c) out.rgba.push_back(static_cast<std::uint8_t>(sum[3] != 0 ? sum[c] / sum[3] : 0));
            out.rgba.push_back(static_cast<std::uint8_t>(sum[3] * 255 / (kFine * kFine)));
        }
    }
    return out;
}

}  // namespace rac3
