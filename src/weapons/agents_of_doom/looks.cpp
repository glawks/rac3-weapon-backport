// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/agents_of_doom/looks.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::agents_of_doom {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr float kParticle = 1.0f / 210000.0f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr float kGrowth = 0.666666687f;  // units a tick: the Dread blast's radius
constexpr std::size_t kMostFlames = 300;

float eased_out(float t) { return t * (2.0f - t); }  // quad_ease_out
}  // namespace

void Looks::clear() {
    clear_art();
    clear_comets();
    m_before.clear(), m_now.clear();
    m_flames.clear();
    m_burns = {};
}

void Looks::start(const Eye& eye) {
    begin(eye);
    age_comets();
    ++m_ticks;
    m_before = std::move(m_now);
    m_now.clear();
}

void Looks::flat_square(Vec at, Vec normal, float half, float angle, Art art, std::uint32_t colour) {
    const Vec up = unit(normal, kUp);
    const Vec flat = unit(cross(up, std::fabs(up.x) < 0.9f ? Vec{1.0f, 0.0f, 0.0f} : Vec{0.0f, 1.0f, 0.0f}));
    const Vec x = turned(flat, up, angle) * half, y = cross(up, x);
    Quad q;
    q.picture = static_cast<int>(art), q.blend = Quad::Blend::Cover, q.hides = false;
    q.corners = {{{at - x + y, colour, {0.0f, 0.0f}}, {at - x - y, colour, {0.0f, 1.0f}},
                  {at + x + y, colour, {1.0f, 0.0f}}, {at + x - y, colour, {1.0f, 1.0f}}}};
    add(q);
}

// agents_landing_marker_draw: two squares on the ground, one turning each way.
void Looks::landing(Vec at, Vec normal, bool good) {
    const int round = m_pace.ticks(180);
    const float angle = static_cast<float>(m_ticks % round) * 2.0f * kPi / static_cast<float>(round);
    flat_square(at, normal, 1.0f, angle, Art::MarkFirst, good ? 0x70F0F0B0 : 0x4F10107F);
    flat_square(at, normal, 1.0f, -angle, Art::MarkSecond, good ? 0x50F0F0B0 : 0x700000AF);
}

// ---- the agents ----

void Looks::agents(const Agents& all, const Ground& ground, Blasts& blasts, Particles& particles) {
    for (const AgentEvent& e : all.events()) {
        if (e.kind == AgentEvent::Kind::PodOpens) {
            Blast b;
            b.at = e.at;
            b.glares = 30, b.scale = 0.75f;
            blasts.add(b, m_eye.at);
        } else if (e.kind == AgentEvent::Kind::Ends && e.level == 0) {
            Blast b;
            b.at = b.surface = e.at, b.normal = kUp;
            b.sparks = b.sparks2 = b.sparks3 = b.smoke = 20, b.debris = 2;
            b.scale = 0.5f;
            b.dome = b.ground_burst = b.spark_ring = true;
            blasts.add(b, m_eye.at);
        }
    }
    const Shots& shots = all.shots();
    for (const ShotEvent& e : shots.events()) ended(e, blasts, particles);
    for (const Pod& p : all.pods()) {
        Vec at, normal;
        if (ground(p.at + kUp * 0.5f, 40.0f, at, normal)) flat_square(at + kUp * 0.025f, normal, 0.15f, 0.0f, Art::Shadow, 0x38000000);
    }
    for (const Agent& a : all.agents()) agent(all, a, ground);
    for (const Bullet& b : shots.bullets()) bullet(b);
    for (const Rocket& r : shots.rockets()) rocket(r, particles);
    for (const Comet& c : shots.comets()) comet(c.at, c.trail);
    afterglows();
    const Dread* const d = shots.dread();
    step_flames(d == nullptr || d->age > shots.dread_grows() + m_pace.ticks(2));
    if (d != nullptr) {
        dread(*d, shots.dread_grows(), shots.dread_lasts(), particles);
    } else {
        m_burns = {};
    }
    draw_flames();
}

void Looks::agent(const Agents& all, const Agent& a, const Ground& ground) {
    Vec at, normal;
    if (a.opacity > 40 && ground(a.body.at + kUp * 0.5f, 20.0f, at, normal)) {
        const float half = 0.3f * std::max(0.25f, (8.0f - length(a.body.at - at)) / 8.0f);
        flat_square(at + kUp * 0.025f, normal, half, 0.0f, Art::Shadow, with_strength(0u, 56 * std::min(a.opacity, 128) / 128));
    }
    // Its eyes.
    const Vec head = all.part(a, Parts::Head);
    const Vec side = Vec{-std::sin(a.body.heading), std::cos(a.body.heading), 0.0f} * 0.06f;
    const std::uint32_t colour = a.angry() ? 0x40202080 : 0x40802020;
    for (const float which : {-1.0f, 1.0f}) sprite(head + side * which, Art::Glow, colour, 0.1f, 0.08f, 0.0f);

    Vec moves;
    for (const Moved& m : m_before) {
        if (m.id == a.id) moves = a.body.at - m.at;
    }
    m_now.push_back({a.id, a.body.at});

    if (a.jets()) {
        const Vec jet = all.part(a, Parts::Jet);
        struct Puff {
            std::uint32_t from, to;
            float size, end;  // thousands of 210000ths
            int life;
        };
        for (const Puff& p : {Puff{0xCFFF0000, 0x00CF0000, 40, 30, 5}, Puff{0x6000FFFF, 0x00000080, 40, 30, 6}, Puff{0xEFFF7F4F, 0x00FF0000, 30, 10, 4}}) {
            Mote m;
            m.at = jet + jitter(0.025f);
            m.velocity = moves + Vec{0.0f, 0.0f, -m_pace.a_tick(m_random.between(30.0f, 40.0f)) * 0.1f};
            m.art = Art::Smoke;
            m.colour = p.from & 0xFFFFFF, m.turns_to = true, m.colour_end = p.to & 0xFFFFFF;
            m.opacity = static_cast<float>(p.from >> 24);
            m.life = p.life;
            m.size = p.size * 1000.0f * kParticle, m.size_end = p.end * 1000.0f * kParticle;
            m.angle = any_angle(), m.spin = kSpin;
            m_motes.push_back(m);
        }
    }
    if (a.doing == Agent::Doing::Appears) sparkle(a.body.at, 0.35f, 0.6f, false);
    if (a.left < m_pace.ticks(30)) sparkle(a.body.at, 0.5f, 0.75f, true);
}

void Looks::sparkle(Vec at, float least, float most, bool may_cover) {
    const auto green = static_cast<std::uint32_t>((m_random.whole(0, 63) + 16) & 0x3F), red = static_cast<std::uint32_t>(m_random.whole(0, 63) & 0x2F);
    const float spin = m_random.coin() ? 1.0f : 0.0f;
    const Art art = static_cast<Art>(static_cast<int>(Art::Star1) + m_random.whole(0, 3));
    sprite_mote(at + jitter(0.3f), {}, {art, 0x7F0000 | green << 8 | red, m_random.whole(20, 40), 255.0f, 0.0f, 0.001f, m_random.between(least, most), spin,
                                        m_pace.gravity(-0.0018f), may_cover && m_random.whole(0, 3) == 0});
    m_motes.back().bursts = true;
}

// ---- what they shoot ----

void Looks::bullet(const Bullet& b) {
    const float turn = static_cast<float>(b.age) * 20.0f * kDegree;
    sprite(b.at, Art::Ball, 0x207F7F7F, 0.18f, 0.08f, -turn * 1.5f);
    sprite(b.at, Art::Ball, 0x207F7F7F, 0.18f, 0.08f, turn * 0.5f);
    sprite(b.at, Art::Spike, 0x507F7F7F, 0.05f, 0.08f, any_angle());
    const float speed = length(b.velocity);
    const Vec way = unit(b.velocity);
    if (b.gone > 0.5f) {
        // agent_bullet_tracer.
        const float wide = m_random.between(0.14f, 0.22f), half = m_random.between(1.333f, 1.5f);
        const Vec middle = b.at - way * 1.25f;
        ribbon({middle - way * half, wide, 0x7FFFFFFF, 0.0f}, {middle + way * half, wide, 0x7FFFFFFF, 1.0f}, Art::Tracer, Quad::Blend::Add);
    }
    const int count = static_cast<int>(speed / 0.1f);
    const Vec step = count > 0 ? (b.at - b.before) * (1.0f / static_cast<float>(count)) : Vec{};
    Vec at = b.before;
    for (int i = 0; i < count - 2; ++i, at = at + step) {
        const bool pale = m_random.coin();
        const std::uint32_t colour = b.level >= 3 ? (pale ? 0x407FFF : 0x4040FF) : b.level == 2 ? 0x4080FF : pale ? 0x407F7F : 0x40AFAF;
        const int life = m_random.whole(3, 6);
        constexpr float kSize = 63000.0f * kParticle;
        sprite_mote(at, {0.0f, 0.0f, m_pace.a_tick(m_random.between(0.1f, 0.2f))},
                    {Art::Smoke, colour, life, pale ? 64.0f : 96.0f, 0.0f, kSize, kSize + 10000.0f * kParticle * static_cast<float>(life), m_random.either_way(1.0f, 3.0f), 0.0f, !pale});
    }
}

// small_missile_glow_draw with fx_glow_random_roll and fx_arc_glow.
void Looks::rocket(const Rocket& r, Particles& particles) {
    const Vec tail = r.at - unit(r.way) * 0.3f;
    constexpr std::uint32_t kColour = 0x803010;
    const float half = 2.0f * m_random.between(0.3f, 0.4f), turn = any_angle();
    sprite(tail, Art::Missile, with_strength(0x401808u, m_random.whole(0x30, 0x40)), half, 0.25f, turn);
    sprite(tail, Art::Missile, with_strength(kColour, m_random.whole(0x40, 0x7F)), half * 0.5f, 0.25f, turn);
    sprite(tail, Art::Missile, with_strength(0xFFFFFFu, m_random.whole(0x40, 0x7F)), half * 0.25f, 0.25f, turn);
    float wide = m_random.between(0.2f, 0.45f);
    Vec from = tail;
    for (std::size_t i = 1; i < r.trail.size(); i += 2) {
        const bool last = i + 2 >= r.trail.size();
        const Vec to = r.trail[i];
        const float u = static_cast<float>(i) * 0.125f;
        if (length(to - from) > 1e-3f) {
            for (const auto& [part, strength] : {std::array{1.0f, 127.0f}, std::array{1.5f, 63.0f}}) {
                ribbon({from, wide * part, with_strength(kColour, strength), u}, {to, wide * 0.75f * part, with_strength(kColour, last ? 0.0f : strength), u + 0.25f}, Art::Band, Quad::Blend::Add);
            }
        }
        from = to, wide *= 0.75f;
    }
    particles.add(Rising{tail, 50, 100, length(r.at - r.before) * 0.5f, r.age % 2 != 0});
}

// small_blast_spawn: three balls of fire, each of which throws off others, in two shells.
void Looks::small_blast(Vec at, float scale, Particles& particles) {
    constexpr std::array<std::uint32_t, 6> kFrom = {0x4F008FFF, 0x4F008FFF, 0x4F007FFF, 0x4F006FFF, 0x2FFFFFFF, 0x2FFFFFFF};
    constexpr std::array<std::uint32_t, 6> kTo = {0x2F005F7F, 0x2F004F7F, 0x2F003F7F, 0x2F00004F, 0x2F000000, 0x3F000000};
    const auto any = [&] { return unit(jitter(1.0f), kUp); };
    for (int i = 0; i < 3; ++i) {
        const float fast = m_pace.a_tick(m_random.between(8.0f, 10.0f)) * scale;
        const std::uint32_t from = kFrom[static_cast<std::size_t>(m_random.whole(0, 5))], to = kTo[static_cast<std::size_t>(m_random.whole(0, 5))];
        const int life = m_pace.ticks(m_random.whole(25, 30));
        // What particle_fireball_update's curve comes to: three quarters of the size it is given.
        const float size = scale * 400000.0f * kParticle * 0.73f;
        const auto ball = [&](Vec velocity, int delay, float part) {
            Mote m;
            m.at = at, m.velocity = velocity, m.drag = 0.8f;
            m.art = Art::Smoke, m.colour = from & 0xFFFFFF, m.turns_to = true, m.colour_end = to & 0xFFFFFF;
            m.opacity = static_cast<float>(from >> 24), m.opacity_end = static_cast<float>(to >> 24) * 0.25f;
            m.life = life, m.delay = delay;
            m.size = size * 0.2f * part, m.size_end = size * part;
            m.angle = any_angle(), m.spin = kSpin;
            m.smoke = m_random.whole(0, 4) == 0;
            m_motes.push_back(m);
        };
        const Vec way = any() * fast;
        ball(way, 0, 1.0f);
        for (int k = 0; k < 5; ++k) ball(way * 1.4f + any() * (fast * 0.75f), life * 15 / 100, 0.85f);
    }
    particles.add(Dome{at, {}, 20, 0x7F, 0x40, 0, 0x30, scale * 4.0f});
    particles.add(Dome{at, {}, 29, 0x60, 0x20, 0, 0x20, scale * 3.0f});
}

// debris_burst_spawn.
void Looks::wreckage(Vec at, Particles& particles) {
    for (int i = 0; i < 7; ++i) {
        const float around = any_angle(), rise = m_random.between(15.0f, 75.0f) * kDegree, fast = m_random.between(8.0f, 12.0f);
        const Vec way = Vec{std::cos(around) * std::cos(rise), std::sin(around) * std::cos(rise), std::sin(rise)} * fast + kUp * 3.0f;
        particles.add(Debris{at + kUp * 0.3f, way, m_random.whole(60, 90)});
    }
}

void Looks::ended(const ShotEvent& e, Blasts& blasts, Particles& particles) {
    switch (e.kind) {
    case ShotEvent::Kind::BulletHit:
        if (e.level <= 1) {
            Blast b;
            b.at = e.at;
            b.sparks = 5, b.sparks2 = b.sparks3 = b.smoke = b.glares = 2;
            b.scale = 0.2f;
            blasts.add(b, m_eye.at);
        } else {
            // agent_bullet_hit_embers.
            const Vec to_eye = m_eye.at - e.at;
            const float heading = std::atan2(to_eye.y, to_eye.x);
            for (int i = 0; i < 20; ++i) {
                const float fast = m_pace.a_tick(m_random.between(0.5f, 1.0f)), rise = m_random.between(0.0f, 80.0f * kDegree);
                const float turn = heading + m_random.either_way(0.0f, 80.0f * kDegree), size = m_random.between(0.05f, 0.2f);
                const Vec way = Vec{std::cos(turn) * std::cos(rise), std::sin(turn) * std::cos(rise), std::sin(rise)} * fast;
                const int life = m_pace.ticks(30);
                sprite_mote(e.at + jitter(0.1f), way, {Art::Ember, 0x7F7F7F, life, 127.0f, 0.0f, size, size + 500.0f * kParticle * static_cast<float>(life), m_random.either_way(1.0f, 2.0f)});
            }
        }
        break;
    case ShotEvent::Kind::RocketHit: small_blast(e.at, 1.0f, particles); break;
    case ShotEvent::Kind::CometHit: comet_ends(e.at, e.normal, blasts); break;
    case ShotEvent::Kind::DreadStarts:
        m_flames.clear();
        m_burns = {};
        small_blast(e.at + kUp, 2.0f, particles);
        wreckage(e.at, particles);
        {
            // dread_flame_emitter_start: a circle of fire that runs outwards.
            float around = any_angle();
            for (int i = 0; i < 48; ++i, around += 0.13368479907512665f) flame(Flame::Kind::Circle, e.at, around);
        }
        break;
    }
}

// ---- the Dread blast ----

void Looks::dread(const Dread& d, int grows, int lasts, Particles& particles) {
    // Of 60 ticks a second.
    const float age = static_cast<float>(d.age) * (m_pace.pal ? 1.2f : 1.0f), radius = age * kGrowth;
    if (d.age == grows + (lasts - grows) / 2) wreckage(d.at, particles);
    if (d.age <= grows && m_random.coin()) {
        for (int i = 0; i < 2; ++i) flame(Flame::Kind::Inside, d.at, any_angle());
    }
    const float flash = std::max(0.0f, 111.0f - 5.0f * age);
    if (flash > 0.0f) {
        dread_ring(d.at, radius * 2.0f, radius * 0.25f, with_strength(0x204080, flash));
        dread_ring(d.at, radius, radius * 0.125f, with_strength(0x204080, flash));
    }
    const float left = static_cast<float>(lasts - d.age) / static_cast<float>(lasts - grows);
    const auto strength = static_cast<std::uint32_t>(127.0f * std::clamp(left, 0.0f, 1.0f)) << 24;
    m_scroll = std::fmod(m_scroll + 0.04f, 8.0f);
    column(d.at, radius, strength);
    ball(d.at, radius, strength, true);
}

// A band around it, which is seen from both sides.
void Looks::dread_ring(Vec at, float radius, float flat, std::uint32_t colour) {
    struct Row {
        float out, up, v;
    };
    constexpr std::array<Row, 5> kRows = {{{0.4071f, 0.06204f, 0.75f}, {0.451f, 0.04387f, 0.625f}, {0.4692f, 0.0f, 0.5f}, {0.451f, -0.04387f, 0.375f}, {0.4071f, -0.06204f, 0.25f}}};
    constexpr int kPieces = 16;
    for (int i = 0; i < kPieces; ++i) {
        const auto corner = [&](int k, const Row& row) {
            const float a = static_cast<float>(k) * 2.0f * kPi / kPieces;
            return Quad::Corner{at + Vec{std::cos(a) * row.out * radius, std::sin(a) * row.out * radius, row.up * flat + 0.05f}, colour, {static_cast<float>(k) / kPieces, row.v}};
        };
        for (std::size_t r = 0; r + 1 < kRows.size(); ++r) {
            Quad q;
            q.picture = static_cast<int>(Art::Ring), q.hides = false;
            q.corners = {{corner(i, kRows[r]), corner(i + 1, kRows[r]), corner(i, kRows[r + 1]), corner(i + 1, kRows[r + 1])}};
            add(q);
        }
    }
}

// Only what faces the eye.
void Looks::patch(const std::array<Quad::Corner, 4>& corners, Art art, Vec out) {
    const Vec middle = (corners[0].at + corners[1].at + corners[2].at + corners[3].at) * 0.25f;
    if (dot(out, m_eye.at - middle) < 0.0f) return;
    Quad q;
    q.picture = static_cast<int>(art), q.hides = false;
    q.corners = corners;
    add(q);
}

// dread_blast_column_draw: a stem that is wider at its foot and its top.
void Looks::column(Vec at, float radius, std::uint32_t strength) {
    constexpr int kUpwards = 8;
    constexpr float kOut = 0.1955f, kFoot = -0.001052f, kTop = 0.1553f;
    const auto corner = [&](int k, int row) {
        const float a = static_cast<float>(k) * 2.0f * kPi / kAround, part = static_cast<float>(row) / kUpwards;
        const float up = (kFoot + (kTop - kFoot) * part) * radius * 0.865f, out = kOut * (std::cos(up) + 2.0f);
        return Quad::Corner{at + Vec{std::cos(a) * out, std::sin(a) * out, up}, 0x808080 | (row == 0 ? 0 : strength),
                            {static_cast<float>(k) / kAround - up * 0.125f, 0.159f + 0.637f * part - m_scroll}};
    };
    for (int k = 0; k < static_cast<int>(kAround); ++k) {
        const float a = (static_cast<float>(k) + 0.5f) * 2.0f * kPi / kAround;
        for (int row = 0; row < kUpwards; ++row) patch({corner(k, row), corner(k + 1, row), corner(k, row + 1), corner(k + 1, row + 1)}, Art::Column, {std::cos(a), std::sin(a), 0.0f});
    }
}

// dread_blast_ball_draw: the cap on it, with a flame on each of its faces.
void Looks::ball(Vec at, float radius, std::uint32_t strength, bool burns) {
    const float wide = radius * 0.0625f + 1.0f;
    const auto corner = [&](int k, int row) {
        const float a = static_cast<float>(k) * 2.0f * kPi / kAround, b = (static_cast<float>(row) / kUpBall - 0.5f) * kPi;
        Vec p = {std::cos(a) * std::cos(b) * wide, std::sin(a) * std::cos(b) * wide, std::sin(b)};
        const float ripple = std::max(0.0f, 1.5f - std::hypot(p.x, p.y) / 1.5f);
        p.z += eased_out(ripple / 1.5f) * 1.5f * radius * 0.00825f + radius * 0.15f;
        return Quad::Corner{at + p, 0x808080 | strength, {static_cast<float>(k) * 0.24972f - 0.99835f, static_cast<float>(row) * 0.1314f - 0.2885f - m_scroll}};
    };
    const Vec centre = at + kUp * (radius * 0.15f);
    std::array<Vec, kBallFaces> middles;
    for (int k = 0; k < static_cast<int>(kAround); ++k) {
        for (int row = 0; row < static_cast<int>(kUpBall); ++row) {
            const std::array<Quad::Corner, 4> c = {corner(k, row), corner(k + 1, row), corner(k, row + 1), corner(k + 1, row + 1)};
            const std::size_t face = static_cast<std::size_t>(row) * kAround + static_cast<std::size_t>(k);
            const Vec middle = (c[0].at + c[1].at + c[2].at + c[3].at) * 0.25f, out = middle - centre;
            middles[face] = middle;
            if (strength == 0) continue;
            patch(c, Art::Column, out);
            if (burns && !m_burns[face] && dot(out, m_eye.at - middle) > 0.0f) {
                m_burns[face] = true;
                flame(Flame::Kind::OnBall, middle, any_angle(), face);
            }
        }
    }
    for (Flame& f : m_flames) {
        if (f.kind == Flame::Kind::OnBall) f.at = middles[f.face];
    }
}

// flame_particle_allocate.
void Looks::flame(Flame::Kind kind, Vec at, float around, std::size_t face) {
    if (m_flames.size() >= kMostFlames) return;
    Flame f;
    f.kind = kind, f.face = face;
    f.way = {std::cos(around), std::sin(around), 0.0f};
    f.opacity = static_cast<float>(m_random.whole(95, 127));
    f.angle = any_angle();
    f.spin = f.spin_now = m_random.either_way(18.0f, 1225.0f / 60.0f) * kDegree;
    int dark = m_random.whole(0, 13), life = m_random.whole(100, 120);
    switch (kind) {
    case Flame::Kind::Inside:
        f.rises = 0.166666672f * m_random.between(0.0f, 1.25f);
        f.size = m_random.between(0.25f, 0.35f), f.size_end = m_random.between(0.75f, 1.0f);
        f.at = at + f.way * m_random.between(0.15f, 0.75f);
        break;
    case Flame::Kind::OnBall:
        f.size = m_random.between(0.25f, 0.5f), f.size_end = m_random.between(1.0f, 1.5f);
        f.at = at;
        break;
    case Flame::Kind::Circle:
        dark = m_random.whole(1, 10), life = 90;
        f.size = m_random.between(0.15f, 0.25f) * 0.5f, f.size_end = m_random.between(0.5f, 0.8f) * 1.15f;
        f.speed = m_pace.a_tick(3.5f);
        f.spin_end = m_random.either_way(3.0f, 6.0f) * kDegree;
        f.at = at + kUp * 0.2f + f.way * 0.75f;
        break;
    }
    f.to = static_cast<std::uint32_t>(dark) * 0x10101u;
    f.life = m_pace.ticks(life);
    f.size_now = f.size;
    m_flames.push_back(f);
}

// dread_flame_particles_update.
void Looks::step_flames(bool dies) {
    for (Flame& f : m_flames) {
        ++f.age;
        const float t = std::min(1.0f, static_cast<float>(f.age) / static_cast<float>(f.life));
        if (!f.ends || f.kind != Flame::Kind::Circle) {
            f.size_now = f.size + (f.size_end - f.size) * t;
            f.at = f.at + f.way * (f.speed * eased_out(t)) + kUp * (m_pace.a_tick(60.0f) * f.rises * (1.0f - t));
            f.spin_now = f.spin + (f.spin_end - f.spin) * t;
        } else {
            f.at = f.at + f.way * f.speed;
        }
        if (!f.ends) f.colour = between_colours(0x103080, f.to, t);
        f.angle += f.spin_now;
        const bool over = f.age >= f.life;
        if (!f.ends && (over || (dies && f.kind != Flame::Kind::Circle))) {
            f.ends = true;
            f.size = f.size_now, f.spin = f.spin_now, f.rises *= 1.0f - t;
            f.age = 0, f.life = m_pace.ticks(over ? 55 : m_random.whole(30, 45));
        }
    }
    m_flames.erase(std::remove_if(m_flames.begin(), m_flames.end(), [](const Flame& f) { return f.ends && f.age >= f.life; }), m_flames.end());
}

void Looks::draw_flames() {
    for (const Flame& f : m_flames) {
        const float t = static_cast<float>(f.age) / static_cast<float>(f.life);
        const float opacity = f.ends ? f.opacity * (1.0f - t * t) : f.opacity;
        sprite(f.at, Art::Fire, with_strength(f.colour, opacity), f.size_now, 0.25f, f.angle);
        if (!m_quads.empty()) m_quads.back().blend = Quad::Blend::Cover;
    }
}

void Looks::finish() { motes(); }

}  // namespace rac3::agents_of_doom
