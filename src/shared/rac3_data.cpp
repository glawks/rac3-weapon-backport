// SPDX-License-Identifier: GPL-3.0-or-later
// The formats as OpenRAC reads them: port/assets/disc/wad.cpp, port/assets/sound/sound_bank.cpp and
// adpcm.cpp, port/audio/sound_player.cpp and pitch.cpp, and its extractor.
#include "shared/rac3_data.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "shared/random.hpp"

namespace rac3 {

namespace fs = std::filesystem;

namespace {
[[noreturn]] void fail(const std::string& what) { throw std::runtime_error(what); }

template <class T>
T get(const Bytes& data, std::size_t at) {
    if (at > data.size() || data.size() - at < sizeof(T)) fail("the file ends too early");
    T value;
    std::memcpy(&value, data.data() + at, sizeof value);
    return value;
}

std::size_t place(const Bytes& data, std::size_t at) {
    const auto value = get<std::int32_t>(data, at);
    if (value < 0) fail("an offset below 0");
    return static_cast<std::size_t>(value);
}

template <class T>
void put(Bytes& out, T value) {
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(&value);
    out.insert(out.end(), bytes, bytes + sizeof value);
}

constexpr std::size_t kSector = 2048;
constexpr double kPi = 3.14159265358979;
}  // namespace

Bytes read_file(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) fail("cannot read " + path.u8string());
    return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void write_file(const fs::path& path, const Bytes& data) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    out.close();
    if (!out) fail("cannot write " + path.u8string());
}

// ---- compression ----

Bytes unpack_wad(const std::uint8_t* data, std::size_t size) {
    constexpr std::size_t kHeader = 16;
    if (size < kHeader || std::memcmp(data, "WAD", 3) != 0) fail("not compressed as expected");
    std::uint32_t packed = 0;
    std::memcpy(&packed, data + 3, sizeof packed);
    if (packed < kHeader || packed > size) fail("compressed data that ends too early");
    const std::uint8_t* in = data + kHeader;
    const std::size_t end = packed - kHeader;
    std::size_t at = 0;
    Bytes out;
    const auto next = [&]() -> std::size_t {
        if (at >= end) fail("compressed data that ends too early");
        return in[at++];
    };
    const auto literals = [&](std::size_t count) {
        if (end - at < count) fail("compressed data that ends too early");
        out.insert(out.end(), in + at, in + at + count);
        at += count;
    };
    while (at < end) {
        const std::size_t flag = next();
        if (flag < 0x10) {
            literals(flag == 0 ? next() + 18 : flag + 3);
            continue;
        }
        std::size_t length = 0, back = 0, after = 0;
        if (flag < 0x20) {
            length = flag & 7;
            if (length == 0) length = next() + 7;
            after = next();
            back = next() * 0x40 + (after >> 2);
            const std::size_t far = flag >> 3 & 1;
            if (far == 0 && back == 0) {
                if (length == 1) {
                    literals(after & 3);
                } else {
                    at = (at + 0xFFF) & ~std::size_t{0xFFF};
                }
                continue;
            }
            length += 2;
            back += 0x4000 * (far + 1);
        } else if (flag < 0x40) {
            length = flag & 0x1F;
            if (length == 0) length = next() + 0x1F;
            length += 2;
            after = next();
            back = next() * 0x40 + (after >> 2) + 1;
        } else {
            length = (flag >> 5) + 1;
            back = next() * 8 + (flag >> 2 & 7) + 1;
            after = flag;
        }
        if (back > out.size()) fail("compressed data that points before its start");
        // Byte by byte: it may repeat what it has just written.
        for (std::size_t i = 0; i < length; ++i) out.push_back(out[out.size() - back]);
        literals(after & 3);
    }
    return out;
}

// ---- pictures ----

Bytes png(const Bytes& rgba, int width, int height) {
    const auto side = static_cast<std::size_t>(width) * 4;
    if (width <= 0 || height <= 0 || rgba.size() != side * static_cast<std::size_t>(height)) fail("a picture of the wrong size");
    const auto big = [](Bytes& out, std::uint32_t v) {
        for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<std::uint8_t>(v >> shift));
    };
    Bytes out = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    const auto chunk = [&](const char* kind, const Bytes& body) {
        big(out, static_cast<std::uint32_t>(body.size()));
        const std::size_t from = out.size();
        out.insert(out.end(), kind, kind + 4);
        out.insert(out.end(), body.begin(), body.end());
        std::uint32_t crc = 0xFFFFFFFF;
        for (std::size_t i = from; i < out.size(); ++i) {
            crc ^= out[i];
            for (int bit = 0; bit < 8; ++bit) crc = crc >> 1 ^ ((crc & 1) != 0 ? 0xEDB88320 : 0);
        }
        big(out, ~crc);
    };
    Bytes header;
    big(header, static_cast<std::uint32_t>(width));
    big(header, static_cast<std::uint32_t>(height));
    header.insert(header.end(), {8, 6, 0, 0, 0});
    chunk("IHDR", header);
    Bytes rows;
    for (std::size_t y = 0; y < static_cast<std::size_t>(height); ++y) {
        rows.push_back(0);
        rows.insert(rows.end(), rgba.begin() + static_cast<std::ptrdiff_t>(y * side),
                    rgba.begin() + static_cast<std::ptrdiff_t>((y + 1) * side));
    }
    // Stored as they are, in blocks of at most 65535.
    Bytes body = {0x78, 0x01};
    std::uint32_t a = 1, b = 0;
    for (const std::uint8_t v : rows) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    for (std::size_t at = 0; at < rows.size();) {
        const std::size_t count = std::min<std::size_t>(rows.size() - at, 65535);
        body.push_back(at + count == rows.size() ? 1 : 0);
        put(body, static_cast<std::uint16_t>(count));
        put(body, static_cast<std::uint16_t>(~count));
        body.insert(body.end(), rows.begin() + static_cast<std::ptrdiff_t>(at),
                    rows.begin() + static_cast<std::ptrdiff_t>(at + count));
        at += count;
    }
    big(body, b << 16 | a);
    chunk("IDAT", body);
    chunk("IEND", {});
    return out;
}

// ---- a level ----

Rac3Level::Rac3Level(const fs::path& file) : m_file(read_file(file)) {
    m_bank_end = place(m_file, 0x10) * kSector;
    m_index = section(1);
    m_core = section(9);
}

Bytes Rac3Level::section(std::size_t number) const {
    const std::size_t at = m_bank_end + place(m_file, m_bank_end + number * 8), size = place(m_file, m_bank_end + number * 8 + 4);
    if (at > m_file.size() || m_file.size() - at < size) fail("a level that ends too early");
    const std::uint8_t* data = m_file.data() + at;
    return size > 3 && std::memcmp(data, "WAD", 3) == 0 ? unpack_wad(data, size) : Bytes(data, data + size);
}

// Effect picture `number`, as the level has it.
EffectPicture Rac3Level::effect(int number) const {
    const std::size_t count = place(m_index, 0x58), table = place(m_index, 0x5C), bank = place(m_index, 0x68);
    if (number < 0 || static_cast<std::size_t>(number) >= count) fail("no effect picture " + std::to_string(number));
    const std::size_t entry = table + static_cast<std::size_t>(number) * 16;
    return picture_at(bank + place(m_index, entry), bank + place(m_index, entry + 4), place(m_index, entry + 8), place(m_index, entry + 12));
}

// They are square, and a word lies between the places of the palette and the pixels.
EffectPicture Rac3Level::particle(int number) const {
    const std::size_t count = place(m_index, 0x50), table = place(m_index, 0x54), bank = place(m_index, 0x64);
    if (number < 0 || static_cast<std::size_t>(number) >= count) fail("no particle picture " + std::to_string(number));
    const std::size_t entry = table + static_cast<std::size_t>(number) * 16, side = place(m_index, entry + 12);
    return picture_at(bank + place(m_index, entry), bank + place(m_index, entry + 8), side, side);
}

EffectPicture Rac3Level::picture_at(std::size_t palette, std::size_t pixels, std::size_t width, std::size_t height) const {
    const std::size_t size = width * height;
    if (width == 0 || height == 0 || width > 1024 || height > 1024) fail("an effect picture of a strange size");
    if (palette > m_core.size() || m_core.size() - palette < EffectPicture::kPalette || pixels > m_core.size() ||
        m_core.size() - pixels < size) {
        fail("an effect picture that ends too early");
    }
    EffectPicture p;
    p.width = static_cast<int>(width), p.height = static_cast<int>(height);
    p.palette.assign(m_core.data() + palette, m_core.data() + palette + EffectPicture::kPalette);
    p.pixels.assign(m_core.data() + pixels, m_core.data() + pixels + size);
    return p;
}

Bytes Rac3Level::effect_picture(int number) const {
    const EffectPicture p = effect(number);
    Bytes rgba;
    for (const std::uint8_t index : p.pixels) {
        const std::size_t colour = EffectPicture::console_order(index);
        for (std::size_t c = 0; c < 4; ++c) {
            const int value = p.palette[colour * 4 + c];
            // 128 is fully opaque there.
            rgba.push_back(static_cast<std::uint8_t>(c == 3 ? std::min(value * 2, 255) : value));
        }
    }
    return png(rgba, p.width, p.height);
}

// RAC1's layout: a list of ids, the frames of each, and where a frame's palette and pixels are, each in
// one of five banks.
Bytes Rac3Level::icon(int id) const {
    const Bytes head = section(3);
    const std::size_t count = get<std::uint16_t>(head, 0), ids = place(head, 4), frames = place(head, 8);
    std::size_t entry = 0;
    while (entry < count && get<std::uint16_t>(head, ids + entry * 8) != id) ++entry;
    if (entry == count) fail("no icon " + std::to_string(id));
    const std::size_t frame = frames + std::size_t{4} * get<std::uint16_t>(head, ids + entry * 8 + 4);
    const std::size_t palette = get<std::uint16_t>(head, frame), pixels = get<std::uint16_t>(head, frame + 2);
    // Each bank's list ends where the next one's starts.
    const auto bank = [&](std::size_t ends, std::size_t number) {
        for (std::size_t b = 0; b < 5; ++b) {
            if (number < place(head, ends + b * 4)) return section(4 + b);
        }
        fail("an icon in no bank");
    };
    const Bytes colours = bank(0x14, palette), shape = bank(0x34, pixels);
    const std::size_t from = get<std::uint32_t>(head, place(head, 12) + palette * 8) & 0x7FFFFFFF;
    const std::size_t place_of = place(head, 16) + pixels * 8;
    const std::size_t at = get<std::uint32_t>(head, place_of) & 0x7FFFFFFF;
    const int wide = get<std::uint8_t>(head, place_of + 6), high = get<std::uint8_t>(head, place_of + 7);
    if (wide > 9 || high > 9) fail("an icon of a strange size");
    Bytes rgba;
    for (std::size_t i = 0; i < std::size_t{1} << (wide + high); ++i) {
        const std::size_t colour = EffectPicture::console_order(get<std::uint8_t>(shape, at + i));
        for (std::size_t c = 0; c < 4; ++c) {
            const int value = get<std::uint8_t>(colours, from + colour * 4 + c);
            rgba.push_back(static_cast<std::uint8_t>(c == 3 ? std::min(value * 2, 255) : value));
        }
    }
    return png(rgba, 1 << wide, 1 << high);
}

// In the level's "gameplay" data: how many there are, their size, and for each its place and its id.
std::string Rac3Level::text(int id) const {
    const std::size_t at = place(m_file, 0x20) * kSector;
    if (at == 0 || at >= m_file.size()) fail("a level without its texts");
    const Bytes data = unpack_wad(m_file.data() + at, m_file.size() - at);
    const std::size_t table = place(data, 0x10), count = place(data, table), first = table + 8;
    for (std::size_t i = 0; i < count; ++i) {
        if (get<std::int32_t>(data, first + i * 16 + 4) != id) continue;
        std::string out;
        for (std::size_t c = first + place(data, first + i * 16);; ++c) {
            const auto letter = get<std::uint8_t>(data, c);
            if (letter == 0) return out;
            if (letter >= 0x20) out += static_cast<char>(letter);
        }
    }
    return {};
}

SoundBank Rac3Level::sounds() const {
    if (m_bank_end > m_file.size() || m_bank_end < kSector) fail("a level without its sounds");
    return SoundBank(Bytes(m_file.begin() + kSector, m_file.begin() + static_cast<std::ptrdiff_t>(m_bank_end)));
}

std::size_t Rac3Level::sound_of(int moby_class, int number) const {
    const std::size_t count = place(m_index, 0x18), table = place(m_index, 0x1C), base = place(m_index, 0x70);
    for (std::size_t i = 0; i < count; ++i) {
        if (get<std::int32_t>(m_index, table + i * 32 + 4) != moby_class) continue;
        const int offset = get<std::int16_t>(m_index, base + 8 + i * 4), sounds = get<std::int16_t>(m_index, base + 10 + i * 4);
        // The first of its entries is not one.
        if (offset < 0 || number + 1 >= sounds) break;
        const auto sound = get<std::uint16_t>(m_index, base + static_cast<std::size_t>(offset + (number + 1) * 4));
        if (sound != 0xFFFF) return sound;
    }
    fail("class " + std::to_string(moby_class) + " has no sound " + std::to_string(number));
}

// ---- sounds ----

namespace {
constexpr int kRate = 48000;
constexpr int kStep = kRate / 240;  // samples in a tick of the sound library

struct Sample {
    std::vector<float> values;
    std::size_t loop = 0;
    bool loops = false;
};

Sample decode(const Bytes& data, std::size_t at) {
    static constexpr int kFirst[5] = {0, 60, 115, 98, 122}, kSecond[5] = {0, 0, -52, -55, -60};
    Sample s;
    int h1 = 0, h2 = 0;
    for (;; at += 16) {
        const int head = get<std::uint8_t>(data, at), flags = get<std::uint8_t>(data, at + 1);
        const int shift = head & 15, filter = std::min(head >> 4, 4);
        if ((flags & 4) != 0) s.loop = s.values.size();
        for (std::size_t i = 0; i < 28; ++i) {
            const int nibble = get<std::uint8_t>(data, at + 2 + i / 2) >> (i & 1) * 4 & 15;
            const int value = std::clamp((((nibble ^ 8) - 8) * 4096 >> shift) +
                                             ((kFirst[filter] * h1 + kSecond[filter] * h2 + 32) >> 6), -32768, 32767);
            h2 = h1;
            h1 = value;
            s.values.push_back(static_cast<float>(value) / 32768.0f);
        }
        if ((flags & 1) == 0) continue;
        s.loops = (flags & 2) != 0;
        return s;
    }
}

// The console's volume envelope, a sample at a time.
class Envelope {
public:
    Envelope(int first, int second) : m_first(first), m_second(second) {}
    void let_go() { m_phase = 3; }
    bool over() const { return m_phase == 3 && m_level <= 0; }

    float next() {
        if (m_wait > 0) {
            --m_wait;
            return static_cast<float>(m_level) / 32767.0f;
        }
        const int hold = std::min(((m_first & 15) + 1) * 0x800, 0x7FFF);
        switch (m_phase) {
            case 0:
                move(m_first >> 10 & 31, 7 - (m_first >> 8 & 3), (m_first & 0x8000) != 0);
                if (m_level >= 0x7FFF) m_phase = 1;
                break;
            case 1:
                move(m_first >> 4 & 15, -8, true);
                if (m_level <= hold) m_phase = 2;
                break;
            case 2: {
                const int step = m_second >> 6 & 3;
                move(m_second >> 8 & 31, (m_second & 0x4000) != 0 ? step - 8 : 7 - step, (m_second & 0x8000) != 0);
                break;
            }
            default:
                move(m_second & 31, -8, (m_second & 32) != 0);
        }
        return static_cast<float>(m_level) / 32767.0f;
    }

private:
    void move(int shift, int step, bool curved) {
        int ticks = 1 << std::max(0, shift - 11);
        int by = step * (1 << std::max(0, 11 - shift));
        if (curved && step > 0 && m_level > 0x6000) ticks *= 4;
        if (curved && step < 0) by = static_cast<int>(std::floor(static_cast<double>(by) * m_level / 32768.0));
        m_level = std::clamp(m_level + by, 0, 0x7FFF);
        m_wait = ticks - 1;
    }

    int m_first, m_second, m_phase = 0, m_level = 0, m_wait = 0;
};

struct Voice {
    Sample sample;
    Envelope envelope;
    double at = 0.0;
    int note = 0;  // in 128ths of a semitone: what it plays at a pitch of 0
    int bend_down = 0, bend_up = 0;
    float left = 0.0f, right = 0.0f;
    bool slower = false;  // a sample of 44100 a second
    bool over = false;
};
}  // namespace

SoundBank::SoundBank(Bytes data) : m_data(std::move(data)) {
    if (get<std::uint32_t>(m_data, 0) != 3 || get<std::uint32_t>(m_data, 4) < 2) fail("not a sound bank");
    m_block = get<std::uint32_t>(m_data, 8);
    m_samples = get<std::uint32_t>(m_data, 16);
    if (get<std::uint32_t>(m_data, m_block) != 0x6B6C4253) fail("a sound bank of another kind");  // "SBlk"
}

std::vector<float> SoundBank::played(std::size_t sound, int volume, int pitch, std::uint32_t seed, bool held) const {
    const auto count = static_cast<std::size_t>(std::max<int>(get<std::int16_t>(m_data, m_block + 0x16), 0));
    if (sound >= count) fail("no sound " + std::to_string(sound));
    const std::size_t entry = m_block + get<std::uint32_t>(m_data, m_block + 0x1C) + sound * 12;
    const std::size_t steps = m_block + get<std::uint32_t>(m_data, m_block + 0x20) + get<std::uint32_t>(m_data, entry + 8);
    const std::size_t tones = m_block + get<std::uint32_t>(m_data, m_block + 0x34);
    const int step_count = get<std::uint8_t>(m_data, entry + 4);
    const int own = std::clamp(get<std::int8_t>(m_data, entry) * volume >> 10, 0, 127);

    Random random(seed);
    const auto kind_of = [&](int i) { return static_cast<int>(get<std::uint32_t>(m_data, steps + static_cast<std::size_t>(i) * 8) >> 24); };
    const auto delay_of = [&](int i) { return get<std::int32_t>(m_data, steps + static_cast<std::size_t>(i) * 8 + 4); };
    const auto argument = [&](int i, std::size_t n) { return static_cast<int>(get<std::int8_t>(m_data, steps + static_cast<std::size_t>(i) * 8 + n)); };
    const auto find = [&](int kind, int from, int way, int mark) {
        for (int i = from; i >= 0 && i < step_count; i += way) {
            if (kind_of(i) == kind && (mark < 0 || argument(i, 0) == mark)) return i;
        }
        return -1;
    };
    std::array<int, 4> registers{};
    const auto reg = [&](int n) -> int& { return registers[static_cast<std::size_t>(n) & 3]; };
    std::vector<Voice> voices;
    int bend = 0;

    const auto start = [&](int i) {
        const std::size_t tone = tones + (get<std::uint32_t>(m_data, steps + static_cast<std::size_t>(i) * 8) & 0xFFFFFF);
        const auto field = [&](std::size_t n) { return static_cast<int>(get<std::int8_t>(m_data, tone + n)); };
        int loud = field(1);
        if (loud < 0) loud = loud >= -4 ? reg(-loud - 1) : 0;
        // The library's volume, and the group's, which squares it.
        const float gain = static_cast<float>(std::max(loud, 0) * own) / (127.0f * 127.0f);
        const double side = get<std::int16_t>(m_data, tone + 4) * kPi / 180.0;
        // Behind counts as in front.
        const double across = (std::asin(std::sin(side)) + kPi / 2.0) / 2.0;
        Voice v{decode(m_data, m_samples + get<std::uint32_t>(m_data, tone + 16)),
                Envelope(get<std::uint16_t>(m_data, tone + 10), get<std::uint16_t>(m_data, tone + 12))};
        const int centre = field(2);
        v.slower = centre >= 0;
        v.note = 60 * 128 + pitch - std::abs(centre) * 128 + field(3);
        v.bend_down = field(8);
        v.bend_up = field(9);
        const float left = gain * static_cast<float>(std::cos(across)), right = gain * static_cast<float>(std::sin(across));
        v.left = left * left;
        v.right = right * right;
        voices.push_back(std::move(v));
    };

    std::vector<float> mix;
    constexpr std::size_t kLongest = 8 * kRate;  // more than any it is asked for
    int at = 0, wait = step_count > 0 ? delay_of(0) : 0;
    while (mix.size() < kLongest * 2) {
        // The steps that are due.
        for (int guard = 0; at < step_count && wait <= 0 && guard < 1000; ++guard) {
            const int now = at++;
            const int a = argument(now, 0), b = argument(now, 1), c = argument(now, 2);
            int more = 0;
            switch (kind_of(now)) {
                case 1:
                case 9: start(now); break;
                case 22:  // back to the start of the loop
                    if (const int to = find(21, now - 1, -1, -1); to >= 0) at = to;
                    break;
                case 23:  // out of the loop
                    if (const int to = find(22, now + 1, 1, -1); to >= 0) at = to + 1;
                    break;
                case 24: at = step_count; break;
                case 26: more = random.whole(0, std::max((a & 0xFF) | (b & 0xFF) << 8, 1) - 1); break;
                case 27: bend = static_cast<int>(random.between(-32768.0f, 32767.0f)) * a / 100; break;
                case 28: bend = a >= 0 ? 0x7FFF * a / 127 : 0x8000 * a / 128; break;
                case 29: bend = std::clamp(bend + 0x7FFF * a / 127, -0x8000, 0x7FFF); break;
                case 30: reg(a) = b; break;
                case 31: reg(a) = random.whole(b, std::max(b, c)); break;
                case 32: reg(a) = std::min(reg(a) + 1, 127); break;
                case 33: reg(a) = std::max(reg(a) - 1, -128); break;
                case 34:  // skips the next step unless it holds
                    if (b == 0 ? reg(a) >= c : b == 1 ? reg(a) != c : c >= reg(a)) ++at;
                    break;
                case 36:
                    if (const int to = find(35, 0, 1, a); to >= 0) at = to;
                    break;
                case 40: reg(b) = std::clamp(reg(b) + a, -128, 127); break;
                case 41:
                    for (Voice& v : voices) v.envelope.let_go();
                    break;
                case 42: voices.clear(); break;
                case 44: reg(b) = reg(a); break;
                default: break;  // marks, and what it does not play: slow waves of the volume or pitch
            }
            wait += more + (at < step_count ? delay_of(at) : 0);
        }
        if (at >= step_count) {
            // Nothing will stop a loop any more.
            for (Voice& v : voices) {
                if (v.sample.loops && !held) v.envelope.let_go();
            }
            if (voices.empty()) break;
        }
        --wait;
        const std::size_t from = mix.size();
        mix.resize(from + 2 * kStep, 0.0f);
        for (Voice& v : voices) {
            const int bent = bend >= 0 ? v.bend_up * (bend * 128) / 0x7FFF : v.bend_down * (bend * 128) / 0x8000;
            const double speed = std::exp2((v.note + bent) / (12.0 * 128.0)) * (v.slower ? 44100.0 / 48000.0 : 1.0);
            for (std::size_t i = 0; i < kStep && !v.over; ++i) {
                const auto whole = static_cast<std::size_t>(v.at);
                const std::vector<float>& s = v.sample.values;
                if (whole >= s.size()) {
                    if (v.sample.loops && v.sample.loop < s.size()) {
                        v.at -= static_cast<double>(s.size() - v.sample.loop);
                        --i;
                        continue;
                    }
                    v.over = true;
                    break;
                }
                const std::size_t after = whole + 1 < s.size() ? whole + 1 : v.sample.loops ? v.sample.loop : whole;
                const auto part = static_cast<float>(v.at - static_cast<double>(whole));
                const float value = (s[whole] + (s[after] - s[whole]) * part) * v.envelope.next();
                mix[from + i * 2] += value * v.left;
                mix[from + i * 2 + 1] += value * v.right;
                v.at += speed;
                if (v.envelope.over()) v.over = true;
            }
        }
        voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& v) { return v.over; }), voices.end());
    }

    return mix;
}

namespace {
Bytes wave_file(const std::vector<float>& mix) {
    Bytes out;
    const auto size = static_cast<std::uint32_t>(mix.size() * 2);
    const auto text = [&](const char* t) { out.insert(out.end(), t, t + 4); };
    text("RIFF"), put(out, 36 + size), text("WAVE"), text("fmt "), put(out, std::uint32_t{16});
    put(out, std::uint16_t{1}), put(out, std::uint16_t{2}), put(out, std::uint32_t{kRate});
    put(out, std::uint32_t{kRate * 4}), put(out, std::uint16_t{4}), put(out, std::uint16_t{16});
    text("data"), put(out, size);
    // Its voices together may be louder than a file can hold: then all of it is a little quieter.
    float loudest = 1.0f;
    for (const float v : mix) loudest = std::max(loudest, std::fabs(v));
    for (const float v : mix) put(out, static_cast<std::int16_t>(v / loudest * 32767.0f));
    return out;
}
}  // namespace

Bytes SoundBank::wav(std::size_t sound, int volume, int pitch, std::uint32_t seed) const {
    return wave_file(played(sound, volume, pitch, seed, false));
}

Bytes SoundBank::loop(std::size_t sound, int volume, int pitch, std::uint32_t seed) const {
    std::vector<float> mix = played(sound, volume, pitch, seed, true);
    // Its start is left out where it is long enough, and its end goes over into its new start.
    const std::size_t second = static_cast<std::size_t>(kRate), all = mix.size() / 2;
    const std::size_t from = all > 4 * second ? second : 0, blend = std::min(second, (all - from) / 4), length = all - from - blend;
    std::vector<float> out(mix.begin() + static_cast<std::ptrdiff_t>(from * 2),
                           mix.begin() + static_cast<std::ptrdiff_t>((from + length) * 2));
    for (std::size_t i = 0; i < blend; ++i) {
        const float in = static_cast<float>(i) / static_cast<float>(blend);
        for (std::size_t side = 0; side < 2; ++side) {
            // As loud all the way: the two have nothing to do with each other.
            out[i * 2 + side] = out[i * 2 + side] * std::sqrt(in) + mix[(from + length + i) * 2 + side] * std::sqrt(1.0f - in);
        }
    }
    return wave_file(out);
}

SoundBank gun_sounds(const fs::path& lumps, int gun) {
    // For each gun: its class, then where its model and its sounds are, each with how long, in sectors.
    constexpr std::size_t kTable = 0x4590, kGuns = 48;
    const Bytes toc = read_file(lumps / "toc.bin");
    for (std::size_t i = 0; i < kGuns; ++i) {
        const std::size_t row = kTable + i * 20;
        if (get<std::int32_t>(toc, row) != gun) continue;
        const std::size_t at = place(toc, row + 12) * kSector, size = place(toc, row + 16) * kSector;
        std::ifstream in(lumps / "global" / "006.bin", std::ios::binary);
        Bytes data(size);
        in.seekg(static_cast<std::streamoff>(at));
        in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size));
        if (!in) fail("the guns' file ends too early");
        return SoundBank(std::move(data));
    }
    fail("no gun of class " + std::to_string(gun) + " on this disc");
}

// ---- models ----

fs::path copy_model(const fs::path& data, const std::string& model, const fs::path& to) {
    fs::path source;
    for (const fs::directory_entry& version : fs::directory_iterator(data / "port")) {
        if (fs::exists(version.path() / fs::u8path(model))) source = version.path() / fs::u8path(model);
    }
    if (source.empty()) fail("no port/<version>/" + model);
    const Bytes glb = read_file(source);
    if (get<std::uint32_t>(glb, 0) != 0x46546C67) fail(model + " is no .glb");
    const std::size_t length = get<std::uint32_t>(glb, 12);
    if (glb.size() < 20 || glb.size() - 20 < length) fail(model + " ends too early");
    const std::string json(glb.begin() + 20, glb.begin() + 20 + static_cast<std::ptrdiff_t>(length));
    const fs::path target = (to / fs::u8path(model)).lexically_normal();
    for (std::size_t at = json.find("\"uri\""); at != std::string::npos; at = json.find("\"uri\"", at + 1)) {
        const std::size_t open = json.find('"', json.find(':', at)), close = json.find('"', open + 1);
        if (open == std::string::npos || close == std::string::npos) break;
        const fs::path picture = fs::u8path(json.substr(open + 1, close - open - 1));
        const fs::path place = (target.parent_path() / picture).lexically_normal();
        // Only what stays inside the folder.
        const fs::path inside = place.lexically_relative(to.lexically_normal());
        if (picture.is_absolute() || inside.empty() || *inside.begin() == "..") fail(model + " names a picture elsewhere");
        write_file(place, read_file((source.parent_path() / picture).lexically_normal()));
    }
    write_file(target, glb);
    return target;
}

}  // namespace rac3
