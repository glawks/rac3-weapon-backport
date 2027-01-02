// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/qwack_o_ray/looks.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace rac3::qwack_o_ray {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr float kParticle = 1.0f / 210000.0f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr std::size_t kStars = 64, kMostFeathers = 60, kFeathers = 10;

Vec around(Vec v, float heading) { return turned(v, kUp, heading); }
}  // namespace

void Looks::clear() {
    clear_art();
    m_homing.clear(), m_stars.clear(), m_feathers.clear();
}

void Looks::start(const Eye& eye) {
    begin(eye);
    for (Homing& h : m_homing) ++h.age;
    m_homing.erase(std::remove_if(m_homing.begin(), m_homing.end(), [](const Homing& h) { return h.age >= h.life; }), m_homing.end());
    for (Feather& f : m_feathers) fall(f);
    m_feathers.erase(std::remove_if(m_feathers.begin(), m_feathers.end(), [](const Feather& f) { return f.life <= 0; }), m_feathers.end());
}

Vec Looks::jitter(float by) {
    const float x = m_random.between(-by, by), y = m_random.between(-by, by), z = m_random.between(-by, by);
    return {x, y, z};
}

Looks::Mote Looks::mote(Vec at, Vec velocity, Art art, std::uint32_t colour, int life, float opacity, float size, float size_end) {
    Mote m;
    m.at = at, m.velocity = velocity;
    m.art = art, m.colour = colour;
    m.life = std::max(1, life);
    m.opacity = opacity;
    m.size = size, m.size_end = size_end;
    m.angle = any_angle();
    return m;
}

// ---- the ray ----

// Two layers of one picture that slide past each other, on the sides that face the eye.
void Looks::tube(const Ray& ray, bool strong) {
    constexpr float kAlong = 0.066667f, kAround = 0.05f;
    const std::uint32_t colour = strong ? 0x6000007F : 0x40FF0000;
    Quad q;
    q.picture = static_cast<int>(Art::Tube), q.hides = false;
    const auto& rings = ray.rings();
    for (std::size_t i = 1; i + 1 < kRayPoints; ++i) {
        const float v0 = m_length_scroll + kAlong * static_cast<float>(i - 1);
        // RAC3 fades its far edge by the strength alone, in V1's colour. Without strength that is the same.
        const std::uint32_t far = i + 2 == kRayPoints ? with_strength(colour, 0) : colour;
        for (std::size_t j = 0; j < kTubeSides; ++j) {
            const std::size_t k = (j + 1) % kTubeSides;
            const Vec out = rings[i][j] + rings[i][k] - ray.points()[i] * 2.0f;
            if (dot(out, m_eye.at - rings[i][j]) <= 0.0f) continue;
            for (const float scroll : {m_first_scroll, m_second_scroll}) {
                const float u = scroll + kAround * static_cast<float>(j);
                q.corners = {{{rings[i + 1][j], far, {v0, u}}, {rings[i + 1][k], far, {v0, u + kAround}},
                              {rings[i][j], colour, {v0 - kAlong, u}}, {rings[i][k], colour, {v0 - kAlong, u + kAround}}}};
                add(q);
            }
        }
    }
}

void Looks::spiral(const std::array<Vec, kRayPoints>& p, std::uint32_t colour) {
    constexpr float kRibbon = 0.05f, kCore = 0.4f, kStretch = 0.9f;
    constexpr std::uint32_t kPale = 0x7F7F7F;
    for (std::size_t i = 0; i + 2 < kRayPoints; ++i) {
        const std::uint32_t from = i == 0 ? kPale : with_strength(kPale, 128), to = i + 3 == kRayPoints ? kPale : with_strength(kPale, 128);
        ribbon({p[i], kRibbon, from, m_ribbon_scroll}, {p[i + 1], kRibbon, to, m_ribbon_scroll + 1.0f}, Art::Ribbon, Quad::Blend::Add);
    }
    for (std::size_t i = 0; i + 1 < kRayPoints; ++i) {
        const std::uint32_t from = i == 0 ? colour : with_strength(colour, 64), to = i + 2 == kRayPoints ? colour : with_strength(colour, 64);
        // Its pieces reach into each other, each as if as far off as the further end.
        const Vec a = p[i] - m_eye.at, b = p[i + 1] - m_eye.at;
        const float far_a = std::max(length(a), 1e-3f), far_b = std::max(length(b), 1e-3f), far = std::max(far_a, far_b);
        const Vec first = m_eye.at + a * (far / far_a), second = m_eye.at + b * (far / far_b), more = (second - first) * kStretch;
        ribbon({first - more, kCore, from, 0.0f}, {second + more, kCore, to, 1.0f}, Art::Core, Quad::Blend::Add);
    }
}

// qwack_beam_pulses_draw: a ring across the ray.
void Looks::pulses(const Ray& ray, bool strong) {
    for (const Pulse& p : ray.pulses()) {
        if (!p.on) continue;
        const std::uint32_t colour = with_strength(strong ? 0x204080u : 0x7F0000u, p.opacity);
        const Vec x = unit(cross(p.way, kUp), {0.0f, 1.0f, 0.0f}) * p.half, y = cross(x, p.way);
        Quad q;
        q.picture = static_cast<int>(Art::Pulse), q.hides = false;
        q.corners = {{{p.at - x + y, colour, {0.0f, 0.0f}}, {p.at - x - y, colour, {0.0f, 1.0f}},
                      {p.at + x + y, colour, {1.0f, 0.0f}}, {p.at + x - y, colour, {1.0f, 1.0f}}}};
        add(q);
    }
}

void Looks::sparks(const Ray& ray, Vec muzzle, Vec barrel, const Vec* target, bool strong) {
    for (std::size_t i = 0; i < 2; ++i) {
        if (m_random.coin()) continue;
        const Vec at = ray.spirals()[i].back();
        const float size = m_random.between(0.1f, 1.7f);
        const std::uint32_t colour = strong ? (i == 0 ? 0x10107Fu : 0x104FFFu) : (i == 0 ? 0x7F1010u : 0xFF4F10u);
        for (const auto& [part, tone] : {std::pair{1.0f, colour}, std::pair{0.7f, 0xFFFFFFu}}) {
            Mote m = mote(at, {}, Art::Sparkle, tone, m_pace.ticks(30), 127.0f, size * 0.1f * part, size * part);
            m.bursts = true, m.spin = (m_random.coin() ? 1.0f : -1.0f) * kSpin;
            m_motes.push_back(m);
        }
    }
    if (m_random.coin()) return;
    constexpr float kFast = 0.2f;
    constexpr std::array<std::uint32_t, 5> kBlue = {0xFF7F30, 0xFF6400, 0xFF2020, 0xFF7F00, 0xFF2020}, kFire = {0x307FFF, 0x0064FF, 0x2020FF, 0x4080FF, 0x204080};
    const Vec side = unit(cross(kUp, barrel), {0.0f, 1.0f, 0.0f}), up = cross(barrel, side);
    Homing h;
    h.at = muzzle + barrel * 0.25f;
    h.velocity = turned(turned(barrel, up, m_random.between(-15.0f, 15.0f) * kDegree), side, m_random.between(-15.0f, 15.0f) * kDegree) * kFast;
    h.colour = (strong ? kFire : kBlue)[static_cast<std::size_t>(m_random.whole(0, 4))];
    h.size = m_random.between(0.1f, 0.7f);
    h.life = std::max(1, static_cast<int>(ray.reach() * 1.2f / kFast)) * (target != nullptr ? 3 : 1);
    h.angle = any_angle();
    m_homing.push_back(h);
}

void Looks::ray(const Ray& ray, Vec muzzle, Vec barrel, const Vec* target, bool strong) {
    const auto scroll = [](float& value, float by, float round) { value = std::fmod(value + by, round); };
    scroll(m_ribbon_scroll, -0.3f, 8.0f), scroll(m_length_scroll, -0.04f, 8.0f);
    scroll(m_first_scroll, -0.01f, 7.0f), scroll(m_second_scroll, 0.01f, 5.0f);
    spiral(ray.spirals()[0], strong ? 0x103FFF : 0xFF3F10);
    spiral(ray.spirals()[1], strong ? 0x4080FF : 0x7F1010);
    pulses(ray, strong);
    const Vec mouth = muzzle + barrel * 0.5f;
    sprite(mouth, Art::Glow, 0x7F804020, 0.4f, 0.0f, 0.0f);
    sprite(mouth, Art::Glow, 0x7FFFFFFF, 0.1f, 0.0f, 0.0f);
    tube(ray, strong);
    sparks(ray, muzzle, barrel, target, strong);

    for (Homing& h : m_homing) {
        if (target != nullptr) {
            const Vec way = *target - h.at;
            const float far = length(way);
            if (far < 2.0f) {
                // Round it, nearer and nearer, and up.
                h.at = h.at + unit(cross(kUp, way), {}) * 0.2f;
                h.velocity = unit(*target - h.at) * (far < 0.5f ? 0.03f : 0.2f);
                h.at.z += 0.02f;
            }
        }
    }
}

// ---- the ducks and their eggs ----

// One sprite of fire.
void Looks::burns(Vec at) {
    const bool yellow = m_random.whole(0, 3) != 0;
    const std::uint32_t colour = yellow ? 0x404000u | static_cast<std::uint32_t>(m_random.whole(64, 100))
                                        : 0x2C2Cu | static_cast<std::uint32_t>(m_random.whole(150, 198)) << 16;
    Mote m = mote(at + jitter(0.02f), kUp * m_pace.a_tick(m_random.between(0.4f, 1.0f)), Art::Fire, colour, m_pace.ticks(m_random.whole(10, 15)), 95.0f,
                  58800.0f * kParticle, 27300.0f * kParticle);
    m.spin = kSpin;
    m_motes.push_back(m);
}

void Looks::shadow(Vec from, float half, const Ground& ground) {
    Vec at, normal;
    if (!ground(from + kUp * 0.5f, 20.0f, at, normal)) return;
    const float size = half * std::max(0.25f, (8.0f - length(from - at)) / 8.0f);
    const Vec up = unit(normal, kUp), x = unit(cross(up, std::fabs(up.x) < 0.9f ? Vec{1.0f, 0.0f, 0.0f} : Vec{0.0f, 1.0f, 0.0f})) * size, y = cross(up, x);
    const Vec place = at + kUp * 0.025f;
    constexpr std::uint32_t kColour = 0x38000000;
    Quad q;
    q.picture = static_cast<int>(Art::Shadow), q.blend = Quad::Blend::Cover, q.hides = false;
    q.corners = {{{place - x + y, kColour, {0.0f, 0.0f}}, {place - x - y, kColour, {0.0f, 1.0f}},
                  {place + x + y, kColour, {1.0f, 0.0f}}, {place + x - y, kColour, {1.0f, 1.0f}}}};
    add(q);
}

// blitzer_duck_particles, blitzer_duck_trail and qwack_duck_v5_glow_draw.
void Looks::blitzer(const Duck& d, const Points& points) {
    const auto at = [&](std::size_t point) { return d.at + around(points.at(point, d.clip, d.moved), d.heading); };
    for (int i = 0; i < 8; ++i) burns(at(static_cast<std::size_t>(m_random.whole(kFirstBurning, kLastBurning))));
    const float size = m_random.between(0.25f, 0.4f);
    Mote m = mote(at(static_cast<std::size_t>(m_random.whole(kFirstBurning, kLastBurning))), kUp * m_pace.a_tick(m_random.between(0.4f, 1.0f)), Art::Smoke,
                  0x404000u | static_cast<std::uint32_t>(m_random.whole(64, 80)), m_pace.ticks(30), 96.0f, size, size);
    m.drag = 0.99f, m.spin = static_cast<float>(m_random.whole(1, 5)) * kSpin, m.smoke = m_random.coin();
    m_motes.push_back(m);
    if (d.doing == Duck::Doing::Attacks) {
        Vec from = at(0);
        const Vec step = unit(d.at - from, {}) * 0.1f;
        for (int i = 0; i < 10; ++i, from = from + step) {
            const bool dark = m_random.coin();
            const int life = m_pace.ticks(m_random.whole(30, 55));
            Mote e = mote(from, kUp * m_pace.a_tick(m_random.between(0.2f, 1.0f)), Art::Smoke, dark ? 0x104080 : 0x4080FF, life, dark ? 64.0f : 80.0f, 0.15f,
                          0.15f + m_random.between(200.0f, 1000.0f) * (dark ? 2.0f : 1.0f) * kParticle * static_cast<float>(life));
            e.spin = m_random.either_way(1.0f, 3.0f) * kSpin, e.smoke = dark;
            m_motes.push_back(e);
        }
    }
    for (std::size_t eye = kFirstEye; eye <= kLastEye; ++eye) sprite(at(eye), Art::Glow, 0x40202080, m_random.between(0.09f, 0.16f), 0.08f, 0.0f);

    // The stars it comes out of.
    if (d.doing != Duck::Doing::Appears) return;
    if (std::none_of(m_stars.begin(), m_stars.end(), [&](const Star& s) { return s.duck == d.id; })) {
        for (std::size_t i = 0; i < kStars; ++i) {
            const float x = m_random.between(-0.65f, 0.65f), y = m_random.between(-0.65f, 0.65f), z = m_random.between(0.3f, 1.0f);
            m_stars.push_back({d.id, {x, y, z}, m_pace.a_tick(m_random.between(300.0f, 550.0f) * kDegree), any_angle(), m_pace.a_tick(m_random.between(300.0f, 550.0f) * kDegree)});
        }
    }
    for (Star& s : m_stars) {
        if (s.duck != d.id) continue;
        s.off = around(s.off, s.turn), s.phase = std::remainder(s.phase + s.spins, 2.0f * kPi);
        const float half = std::sin(s.phase) * 0.25f + 0.5f;
        for (const float angle : {s.phase, -s.phase}) sprite(d.at + s.off, Art::Star, 0x207F7F8F, half, -0.1f, angle);
    }
}

void Looks::duck_ends(const FlockEvent& e, Blasts& blasts) {
    const bool last = e.duck == Kind::Blitzer;
    const auto fewer = [&](int count) { return last ? count : std::max(0, count - static_cast<int>(e.others)); };
    const auto place = [&](float by, float low, float high) {
        const float x = m_random.between(-by, by), y = m_random.between(-by, by);
        return e.at + Vec{x, y, m_random.between(low, high)};
    };
    const auto flat_to_eye = [&](float spread) {
        const Vec to_eye = m_eye.at - e.at;
        const float a = std::atan2(to_eye.y, to_eye.x) + m_random.between(-spread, spread) * kDegree;
        return Vec{std::cos(a), std::sin(a), 0.0f};
    };
    for (int i = 0, n = last ? 30 : fewer(25); i < n; ++i) {
        constexpr float kSize = 150000.0f * kParticle;
        Mote m = mote(place(0.37f, 0.35f, 0.6f), unit(jitter(1.0f), kUp) * m_random.between(0.0025f, 0.02f), Art::Puff, 0x7F7F7F, m_pace.ticks(m_random.whole(30, 57)),
                      79.0f, kSize * 0.2f, kSize);
        m.turns_to = true, m.colour_end = 0x202020, m.smoke = true;
        m.spin = m_random.either_way(0.5f, 2.0f) * kSpin, m.gravity = m_pace.gravity(-0.00034444f);
        m_motes.push_back(m);
    }
    // Scraps of down, and the Blitzer's ash.
    for (int i = 0, n = last ? 50 : fewer(30); i < n; ++i) {
        const float size = last ? m_random.between(0.03f, 0.175f) : m_random.between(0.05f, 0.15f);
        const Vec way = flat_to_eye(150.0f) * m_pace.a_tick(m_random.between(3.0f, 7.0f)) + kUp * m_pace.a_tick(m_random.between(5.0f, 10.0f));
        Mote m = mote(place(0.25f, 0.2f, 0.6f), way, Art::Scrap, last ? 0x050505 : 0x204040, m_pace.ticks(170), last ? 159.0f : 110.0f, size, size);
        m.drag = 0.9f, m.gravity = m_pace.gravity(m_random.between(0.6f, 2.6f) * 0.000277778f);
        m.spin = m_random.either_way(0.5f, 3.0f) * kSpin, m.smoke = last;
        m_motes.push_back(m);
    }
    if (!last) {
        for (std::size_t i = 0; i < kFeathers; ++i) {
            const float size = m_random.between(0.09f, 0.15f) / kMoteHalf;
            Mote m = mote(place(0.25f, 0.3f, 0.6f), (unit(jitter(1.0f), kUp) + kUp * 0.5f) * m_pace.a_tick(m_random.between(2.0f, 4.0f) * 1.5f),
                          m_random.coin() ? Art::Feather1 : Art::Feather2, m_random.coin() ? 0x205050 : 0x50A0A0, m_pace.ticks(m_random.whole(90, 170)), 127.0f, size, size);
            m.drag = 0.95f, m.gravity = m_pace.gravity(0.0008f), m.spin = m_random.either_way(0.5f, 2.0f) * kSpin;
            m_motes.push_back(m);
            if (m_feathers.size() >= kMostFeathers) continue;
            Feather f;
            f.id = m_next++;
            f.at = place(0.25f, 0.3f, 0.6f);
            f.velocity = flat_to_eye(180.0f) * m_random.between(0.05f, 0.1f) + kUp * m_pace.a_tick(m_random.between(3.0f, 5.0f));
            f.heading = any_angle(), f.phase = any_angle();
            f.swings = m_pace.a_tick(m_random.between(200.0f, 370.0f) * kDegree), f.falls = m_pace.a_tick(m_random.between(0.4f, 1.2f));
            f.life = m_pace.ticks(m_random.whole(168, 288));
            fall(f);
            m_feathers.push_back(f);
        }
    }
    if (e.duck != Kind::Plain) {
        Blast b;
        b.at = b.surface = e.at, b.normal = kUp;
        b.sparks = 25, b.sparks2 = b.sparks3 = b.smoke = 20, b.glares = 45, b.debris = 2;
        b.scale = 0.8f;
        b.flash = b.ground_burst = true;
        blasts.add(b, m_eye.at);
    }
}

// qwack_feather_update: it swings from side to side, and slowly down.
void Looks::fall(Feather& f) {
    --f.life;
    f.velocity = f.velocity * 0.97f;
    f.velocity.z = std::max(f.velocity.z - m_pace.gravity(0.00277778f), -f.falls);
    f.at = f.at + f.velocity;
    f.phase = std::remainder(f.phase + f.swings, 2.0f * kPi);
    const float lean = std::sin(f.phase) * 45.0f * kDegree;
    const Vec front = {std::cos(f.heading), std::sin(f.heading), 0.0f}, side = {-front.y, front.x, 0.0f};
    f.x = front, f.y = turned(side, front, lean), f.z = cross(f.x, f.y);
    f.opacity = std::clamp(static_cast<float>(f.life) / 30.0f, 0.0f, 1.0f);
}

void Looks::flock(const Flock& flock, const Points& points, std::size_t level, const Ground& ground, Blasts& blasts) {
    for (const FlockEvent& e : flock.events()) {
        if (e.kind == FlockEvent::Kind::DuckEnds) {
            duck_ends(e, blasts);
        } else if (e.kind == FlockEvent::Kind::EggBursts) {
            Blast b;
            b.at = e.at;
            b.sparks = b.sparks2 = b.sparks3 = 5, b.smoke = 10, b.debris = 3;
            b.scale = 0.3f;
            blasts.add(b, m_eye.at);
        }
    }
    for (const Duck& d : flock.ducks()) {
        shadow(d.at, d.kind == Kind::Blitzer ? 0.6f : 0.4f, ground);
        if (d.kind == Kind::Blitzer) blitzer(d, points);
    }
    m_stars.erase(std::remove_if(m_stars.begin(), m_stars.end(),
                                 [&](const Star& s) {
                                     return std::none_of(flock.ducks().begin(), flock.ducks().end(),
                                                         [&](const Duck& d) { return d.id == s.duck && d.doing == Duck::Doing::Appears; });
                                 }),
                  m_stars.end());
    for (const Egg& e : flock.eggs()) {
        shadow(e.at, 0.15f, ground);
        if (level < 2) continue;
        burns(e.at);
        Mote m = mote(e.at, kUp * m_pace.a_tick(m_random.between(0.4f, 1.0f)), Art::Smoke, 0x202020, m_pace.ticks(20), 64.0f, 0.15f, 0.3f);
        m.smoke = true;
        m_motes.push_back(m);
    }
}

void Looks::finish() {
    for (Homing& h : m_homing) {
        h.at = h.at + h.velocity;
        // As the sparkles do: half of it in the first six ticks.
        const float t = static_cast<float>(h.age) / static_cast<float>(h.life), left = h.age < 6 ? 1.0f - 0.5f * static_cast<float>(h.age) / 5.0f : 0.5f * (1.0f - t);
        const float size = h.size * (h.age < 6 ? 0.1f + 0.45f * static_cast<float>(h.age) / 5.0f : 0.55f + 0.45f * t) * kMoteHalf;
        h.angle += kSpin;
        sprite(h.at, Art::Spark, with_strength(h.colour, 127.0f * left), size, 0.0f, h.angle);
        sprite(h.at, Art::Spark, with_strength(0xFFFFFFu, 127.0f * left), size * 0.7f, 0.0f, -h.angle);
    }
    motes();
}

}  // namespace rac3::qwack_o_ray
