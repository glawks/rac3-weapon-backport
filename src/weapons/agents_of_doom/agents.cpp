// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/agents_of_doom/agents.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::agents_of_doom {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

constexpr int kPodLife = 300;
constexpr float kPodStops = 0.00833333377f;   // units a tick
constexpr float kPodRadius = 0.1f;

constexpr int kAgentLife = 2000, kFades = 30;  // ticks. The first is the same on both kinds of disc
constexpr float kSeen = 30.0f, kSeenSteep = 5.0f * kDegree, kSeenHeading = 20.0f * kDegree;
constexpr float kShootRange = 25.0f, kShootHeading = 90.0f * kDegree;
constexpr float kBlowsUp = 2.0f, kTooFar = 25.0f;
constexpr int kChase = 420, kClaim = 60;
constexpr float kRunGain = 0.00361111108f, kWanderGain = 0.000277777785f, kWander = 0.00416666688f;
constexpr float kShort = 0.5f, kWanderShort = 0.4f;

// The ticks each movement takes at 60 a second.
constexpr std::array<float, 10> kTakes = {240.0f, 80.0f, 60.0f, 40.0f, 120.0f, 132.0f, 18.0f, 82.0f, 32.0f, 60.0f};

Vec ahead(float heading) { return {std::cos(heading), std::sin(heading), 0.0f}; }
}  // namespace

std::array<Vec, kSlots> places_beside(const Master& m) {
    std::array<Vec, kSlots> all;
    for (std::size_t i = 0; i < kSlots; ++i) {
        const float angle = 36.0f * kDegree * static_cast<float>(i + 1);
        const bool outer = i == 0 || i == 3;
        const float far = outer ? 1.475f : i == 1 ? 2.0f : 2.2f;
        all[i] = m.at - m.forward * (outer ? 0.5f : 1.0f) + (m.side * std::cos(angle) + m.up * std::sin(angle)) * far;
    }
    return all;
}

void Agents::clear() {
    m_pods.clear(), m_agents.clear(), m_claims.clear(), m_events.clear();
    m_shots.clear();
    m_shared = 0;
}

Vec Agents::part(const Agent& a, Parts::Part part) const {
    const Vec own = m_parts.at(part, a.move, a.moved), x = ahead(a.body.heading), y = {-x.y, x.x, 0.0f};
    return a.body.at + x * own.x + y * own.y + kUp * own.z;
}

// ---- the pods ----

void Agents::throw_pod(Vec from, Vec velocity) {
    Pod p;
    p.id = m_next++;
    p.at = from, p.velocity = velocity, p.left = m_pace.ticks(kPodLife);
    const float x = m_random.between(-kPi, kPi), y = m_random.between(-kPi, kPi), z = m_random.between(-kPi, kPi);
    const auto any = [&](Vec v) { return turned(turned(turned(v, {1.0f, 0.0f, 0.0f}, x), {0.0f, 1.0f, 0.0f}, y), kUp, z); };
    p.x = any({1.0f, 0.0f, 0.0f}), p.y = any({0.0f, 1.0f, 0.0f}), p.z = any(kUp);
    m_pods.push_back(p);
}

bool Agents::step(Pod& p, Field& field, bool& opens) {
    opens = true;
    const auto turn = [&](Vec axis, float a_second) {
        const float angle = m_pace.a_tick(a_second * kDegree);
        p.x = turned(p.x, axis, angle), p.y = turned(p.y, axis, angle), p.z = turned(p.z, axis, angle);
    };
    turn(p.x, 240.0f), turn(p.y, 650.0f);
    p.x = unit(p.x), p.y = unit(p.y - p.x * dot(p.x, p.y), {0.0f, 1.0f, 0.0f}), p.z = cross(p.x, p.y);
    if (--p.left <= 0 || length(p.velocity) < kPodStops) return false;
    const Vec to = p.at + p.velocity;
    Contact met;
    if (field.meets(p.at, to, kPodRadius, met)) {
        // A little off what it met, so that its agents are not inside it.
        p.at = met.point + unit(met.normal, kUp) * 0.05f;
        opens = !field.hazard(met.point);
        return false;
    }
    p.at = to;
    p.velocity.z -= m_pace.gravity(kPodGravity);
    return true;
}

void Agents::open(const Pod& pod, std::size_t level, const Master& master, Field& field) {
    m_events.push_back({AgentEvent::Kind::PodOpens, pod.at, level});
    for (std::size_t i = 0; i < kAtOnce; ++i) {
        const float far = m_random.between(0.25f, 0.75f);
        const Vec side = i < 2 ? master.forward : master.side;
        Vec at = pod.at + Vec{side.x, side.y, 0.0f} * (i % 2 == 0 ? far : -far);
        Contact wall;
        if (field.wall(pod.at + kUp * 0.1f, at + kUp * 0.1f, wall)) at = pod.at;
        spawn(at, level, master, field);
    }
}

// ---- new agents ----

int Agents::free_slot() const {
    for (int i = 0; i < static_cast<int>(kSlots); ++i) {
        if (std::none_of(m_agents.begin(), m_agents.end(), [&](const Agent& a) { return a.slot == i; })) return i;
    }
    return -1;
}

bool Agents::deploy(std::size_t level, const Master& master, Field& field) {
    bool any = false;
    m_places = places_beside(master);
    while (free_slot() >= 0 && m_agents.size() < kMostAgents) spawn(master.at, level, master, field), any = true;
    return any;
}

void Agents::spawn(Vec at, std::size_t level, const Master& master, Field& field) {
    if (m_agents.size() >= kMostAgents) return;
    Agent a;
    a.body = Walker(m_pace);
    a.id = m_next++;
    a.level = level;
    a.run = m_random.between(6.5f, 8.0f), a.chase = m_random.between(5.5f, 6.5f);
    a.bobs = m_pace.a_tick(m_random.between(75.0f, 200.0f) * kDegree);
    if (level == 1 || level == 2) a.ammo = 50;
    if (level == 3) m_shared = 120;
    if (level >= 4) m_shared = 40;
    a.slot = level >= 3 ? free_slot() : -1;
    a.left = kAgentLife;
    field.noise(Noise::Spawn, at);
    if (a.slot >= 0) {
        a.body.place(m_places[static_cast<std::size_t>(a.slot)], std::atan2(master.forward.y, master.forward.x));
        a.doing = Doing::Appears, a.move = Move::Hover;
        a.pace = m_random.between(0.75f, 1.25f);
        a.timer = m_pace.ticks(30), a.opacity = 0;
    } else {
        a.body.place(at, std::atan2(master.at.y - at.y, master.at.x - at.x));
    }
    m_agents.push_back(a);
}

// ---- the enemies ----

const Foe* Agents::find(Target target, const std::vector<Foe>& foes) {
    const auto at = std::find_if(foes.begin(), foes.end(),
                                 [&](const Foe& f) { return f.target.slot == target.slot && f.target.identity == target.identity; });
    return at == foes.end() ? nullptr : &*at;
}

// target_search_level: RAC3 measures from a fixed heading of the level, not from the one the agent has.
const Foe* Agents::nearest(Vec from, float range, float steepest, float heading, bool unclaimed, const std::vector<Foe>& foes) const {
    const Foe* best = nullptr;
    float best_score = 1e8f;
    for (const Foe& f : foes) {
        const Vec off = f.place - from;
        const float away = length(off), flat = std::hypot(off.x, off.y);
        if (away > range || (steepest > 0.0f && std::fabs(std::atan2(off.z, flat)) > steepest)) continue;
        if (unclaimed && std::any_of(m_claims.begin(), m_claims.end(), [&](const Claim& c) { return c.target.slot == f.target.slot; })) continue;
        const float turn = std::fabs(std::remainder(std::atan2(off.y, off.x) - heading, 2.0f * kPi)), score = away + turn * away;
        if (score < best_score) best = &f, best_score = score;
    }
    return best;
}

void Agents::seek(Agent& a, Field& field) {
    const std::vector<Foe>& foes = field.foes();
    if (a.target) {
        if (const Foe* now = find(a.target, foes)) {
            a.target_at = now->place;
            // RAC3: something of it is within a unit of the agent's middle, or it stands within two.
            a.gets_there = flat_distance(a.body.at, now->place) < kBlowsUp ||
                           length(now->centre - (a.body.at + kUp * 0.3f)) < 1.0f + now->radius * 0.6f;
        } else {
            a.target = {}, a.gets_there = false;
        }
    }
    if (a.slot >= 0 || a.target || a.doing == Doing::Drops || a.doing == Doing::Leaps || a.doing == Doing::Chases) return;
    const Foe* next = nearest(a.body.at, kSeen, kSeenSteep, kSeenHeading, true, foes);
    if (next == nullptr) return;
    a.target = next->target, a.target_at = next->place, a.aim_height = next->aim.z - next->place.z;
    m_claims.push_back({next->target, m_pace.ticks(kClaim)});
    a.chasing = m_pace.ticks(kChase);
    start(a, Doing::Chases);
    play(a, Move::Run);
}

// ---- what each does ----

void Agents::start(Agent& a, Doing doing) { a.doing = doing, a.entered = true, a.routed = false; }

void Agents::play(Agent& a, Move move) {
    if (a.move == move) return;
    a.move = move, a.moved = 0.0f, a.next_step = 0;
}

void Agents::step(std::size_t level, const Balance& balance, const Master& master, Field& field) {
    m_events.clear();
    ++m_ticks;
    m_places = places_beside(master);
    for (Claim& c : m_claims) --c.left;
    m_claims.erase(std::remove_if(m_claims.begin(), m_claims.end(), [](const Claim& c) { return c.left <= 0; }), m_claims.end());

    std::vector<Pod> flying;
    std::vector<Pod> open_now;
    for (Pod& p : m_pods) {
        bool opens = true;
        if (step(p, field, opens)) {
            flying.push_back(p);
        } else if (opens) {
            open_now.push_back(p);
        } else {
            m_events.push_back({AgentEvent::Kind::PodSinks, p.at, level});
        }
    }
    m_pods = std::move(flying);
    for (const Pod& p : open_now) open(p, level, master, field);

    std::vector<Agent> left;
    for (Agent& a : m_agents) {
        a.level = level;
        if (step(a, balance, master, field)) {
            left.push_back(a);
        } else {
            m_claims.clear();  // as target_claims_release does
        }
    }
    m_agents = std::move(left);
    keep_apart(field);
    m_shots.step(field);
}

void Agents::keep_apart(Field& field) {
    for (std::size_t i = 0; i < m_agents.size(); ++i) {
        for (std::size_t k = i + 1; k < m_agents.size(); ++k) {
            Agent &a = m_agents[i], &b = m_agents[k];
            if (a.flying() || b.flying() || std::fabs(a.body.at.z - b.body.at.z) > 0.9f) continue;
            const float apart = flat_distance(a.body.at, b.body.at);
            if (apart >= 0.9f) continue;
            const Vec away = unit(Vec{a.body.at.x - b.body.at.x, a.body.at.y - b.body.at.y, 0.0f}, ahead(static_cast<float>(a.id)));
            const float by = std::min((0.9f - apart) * 0.5f, m_pace.a_tick(3.0f));
            a.body.push(away * by, field), b.body.push(away * -by, field);
        }
    }
}

bool Agents::step(Agent& a, const Balance& balance, const Master& master, Field& field) {
    if (!std::isfinite(length(a.body.at))) return false;
    // Its time is over: it fades out without a blast.
    if (--a.left <= 0) return false;
    if (a.left < m_pace.ticks(kFades)) {
        a.opacity = std::max(0, a.opacity - (m_pace.pal ? 5 : 4));
        a.body.heading += m_pace.a_tick(m_random.between(100.0f, 1440.0f) * kDegree);
        return true;
    }
    seek(a, field);
    if (a.slot < 0 && a.doing != Doing::Drops) {
        const bool checks = (m_ticks + static_cast<int>(a.id)) % m_pace.ticks(60) == 0;
        if (checks) {
            const float away = length(a.body.at - master.at);
            if (away > kTooFar || field.hazard(a.body.at)) {
                blow_up(a, balance, master, field);
                return false;
            }
            // RAC3 puts one that is left behind, and out of the picture, back near the hero.
            if (a.doing != Doing::Chases && (away > 20.0f || std::fabs(a.body.at.z - master.at.z) > 4.0f) && !field.in_view(a.body.at)) {
                Contact ground;
                const Vec behind = master.at - Vec{master.forward.x, master.forward.y, 0.0f};
                if (field.wall(behind + kUp, behind - kUp * 2.0f, ground)) {
                    a.body.place(ground.point, a.body.heading);
                    start(a, Doing::Follows), play(a, Move::Run);
                }
            }
        }
        if (a.gets_there && (a.doing == Doing::Chases || a.doing == Doing::Leaps)) {
            blow_up(a, balance, master, field);
            return false;
        }
    }
    shoot(a, balance, field);

    a.pace = a.flying() ? a.pace : a.move == Move::Walk || a.doing == Doing::Idles ? 1.0f : 2.0f;
    const float before = a.moved;
    a.moved += a.pace * (m_pace.pal ? 1.2f : 1.0f);

    bool stays = true;
    switch (a.doing) {
    case Doing::Appears:
        a.opacity = std::min(128, a.opacity + (m_pace.pal ? 5 : 4));
        a.body.at = m_places[static_cast<std::size_t>(a.slot)];
        a.body.heading = std::remainder(a.body.heading + m_pace.a_tick(m_random.between(100.0f, 1440.0f) * kDegree), 2.0f * kPi);
        if (--a.timer <= 0) a.opacity = 128, start(a, Doing::Hovers);
        break;
    case Doing::Hovers: hover(a, master, field); break;
    case Doing::Drops: drop(a, field); break;
    case Doing::Idles:
        idle(a, master);
        a.body.stand(field);
        break;
    case Doing::Leaps: stays = leap(a, field); break;
    default: stays = walk(a, master, field); break;
    }
    if (!stays) {
        blow_up(a, balance, master, field);
        return false;
    }
    // Its feet, twice in a round.
    const float takes = kTakes[static_cast<std::size_t>(a.move)];
    if (a.move == Move::Run || a.move == Move::Walk) {
        const float half = takes * 0.5f;
        if (static_cast<int>(before / half) != static_cast<int>(a.moved / half)) {
            field.noise(a.next_step == 0 ? Noise::Step : Noise::OtherStep, a.body.at);
            a.next_step ^= 1;
        }
    }
    if (a.move != Move::Leap && a.move != Move::Land) a.moved = std::fmod(a.moved, takes);
    a.entered = false;
    return true;
}

// Along a way that is looked for anew when where it goes has moved, and when it has gone some of it.
void Agents::follow_way(Agent& a, Vec goal, float aim_height, const Walker::Gait& gait, Field& field) {
    const bool looks = (m_ticks + static_cast<int>(a.id)) % 5 == 0;  // RAC3 may look each tick
    if (!a.routed || (looks && (flat_distance(a.way_goal, goal) > 1.0f || flat_distance(a.body.at, a.way) < 0.75f ||
                                flat_distance(a.body.at, a.way_from) > 4.0f))) {
        a.way = a.body.way(goal, aim_height, field);
        a.way_goal = goal, a.way_from = a.body.at, a.routed = true;
    } else if (looks && a.body.straight(goal, field)) {
        a.way = goal;
    }
    a.body.step(a.way, gait, kShort, field);
    a.body.face(a.way);
}

void Agents::wander_goal(Agent& a, const Master& master) {
    const float angle = m_random.between(-kPi, kPi), far = m_random.between(2.0f, 6.0f);
    a.way = master.at + ahead(angle) * far;
}

// States 1, 3 and 5. False when it blows up.
bool Agents::walk(Agent& a, const Master& master, Field& field) {
    if (a.doing == Doing::Wanders) {
        if (a.entered || flat_distance(a.body.at, a.way) <= 0.5f) wander_goal(a, master);
        Vec landing;
        // RAC3 has it walk off any edge here. This keeps it on its ground.
        if (a.body.edge(a.way, field, landing) != Walker::Edge::None) wander_goal(a, master);
        a.body.step(a.way, {m_pace.gravity(kWanderGain), m_pace.a_tick(kWander * 60.0f)}, kWanderShort, field);
        a.body.face_slowly(a.way);
        if (flat_distance(a.body.at, master.at) > 5.5f) start(a, Doing::Follows), play(a, Move::Run);
        return true;
    }
    const bool chases = a.doing == Doing::Chases;
    if (chases && !a.target) {
        start(a, Doing::Follows), play(a, Move::Run);
        return true;
    }
    if (chases && --a.chasing <= 0) return false;
    const Walker::Gait gait = {m_pace.gravity(kRunGain), m_pace.a_tick(chases ? a.chase : a.run)};
    const Vec goal = chases ? a.target_at : master.at;
    Vec landing;
    Walker::Edge edge = a.body.edge(a.routed ? a.way : goal, field, landing);
    // Rather over it than beside it.
    if (edge == Walker::Edge::Nowhere && a.routed) edge = a.body.edge(goal, field, landing);
    if (edge == Walker::Edge::Jump) {
        a.landing = landing.z, a.leaps_up = landing.z > a.body.at.z + 0.5f;
        a.leap_left = flat_distance(landing, a.body.at);
        // RAC3's is the same however wide the gap is, and may end in it. This one gets to the other side.
        a.leap_speed = std::max(m_pace.a_tick(a.leaps_up ? 13.0f : 10.0f), a.leap_left / static_cast<float>(m_pace.ticks(30)));
        a.body.heading = std::atan2(landing.y - a.body.at.y, landing.x - a.body.at.x);
        a.leap_from = a.body.at.z, a.rise = 0.0f;
        start(a, Doing::Leaps), play(a, Move::Leap);
        return true;
    }
    if (edge == Walker::Edge::Nowhere) {
        if (!chases) return false;
        start(a, Doing::Idles), play(a, Move::Flip);
        a.body.face(goal);
        a.target = {};
        return true;
    }
    follow_way(a, goal, chases ? a.aim_height : 1.0f, gait, field);
    // RAC3 steps it a second time in a tick, straight at its enemy.
    if (chases) a.body.step(goal, gait, kShort, field);
    if (!chases && flat_distance(a.body.at, master.at) < m_random.between(1.0f, 4.0f)) start(a, Doing::Idles), play(a, Move::Flip);
    return true;
}

void Agents::idle(Agent& a, const Master& master) {
    if (a.aims_at) a.body.face(a.aims_at_place);
    // At a place in each of the three movements it may go on to another, wander off or follow the hero.
    const float ends = a.move == Move::Flip ? 118.0f : a.move == Move::Duck ? 60.0f : 70.0f;
    if (a.moved < ends) return;
    const bool first = m_random.coin();
    const Move next = a.move == Move::Flip ? (first ? Move::Jumps : Move::Duck)
                      : a.move == Move::Duck ? (first ? Move::Jumps : Move::Flip)
                                             : (first ? Move::Flip : Move::Duck);
    play(a, next);
    const bool wanders = m_random.whole(0, 2) == 0 && !a.aims_at;
    if (flat_distance(a.body.at, master.at) > 4.0f) {
        start(a, Doing::Follows), play(a, Move::Run);
    } else if (wanders) {
        start(a, Doing::Wanders), play(a, Move::Walk);
    }
}

// States 9 and 10: a leap over a gap of nine units, down or up. RAC3's times for it are in its movements' own ticks.
bool Agents::leap(Agent& a, Field& field) {
    const auto tick = [&](float of_60) { return m_pace.gravity(of_60); };
    const auto fast = [&](float of_60) { return m_pace.a_tick(of_60 * 60.0f); };
    float z = a.body.at.z;
    bool flies = false;
    if (a.move == Move::Leap) {
        flies = a.moved >= 14.0f;
        if (flies) {
            if (a.leaps_up) {
                ease(z, a.rise, a.landing + 4.0f, tick(0.0194444451f), tick(0.00555555569f), fast(1.0f));
            } else {
                ease(z, a.rise, a.leap_from + 1.35000002f, tick(0.0194444451f), tick(0.00555555569f), fast(0.5f));
            }
        }
        if (a.moved >= 32.0f) play(a, Move::Fall), a.rise = a.leaps_up ? a.rise : 0.0f;
    } else if (a.move == Move::Fall) {
        flies = true;
        ease(z, a.rise, a.landing, tick(0.0111111114f), tick(0.027777778f), fast(0.633333385f));
        if (std::fabs(a.landing - z) <= (a.leaps_up ? 1.0f : 1.35000002f) && (!a.leaps_up || a.rise <= 0.0f)) play(a, Move::Land);
    } else {
        flies = a.moved <= 56.0f;
        if (a.moved <= 56.0f) {
            ease(z, a.rise, a.landing, tick(a.leaps_up ? 0.0111111114f : 0.00833333377f), tick(0.027777778f), fast(a.leaps_up ? 0.633333385f : 0.125f));
        }
        if (a.moved >= 82.0f) {
            start(a, a.target ? Doing::Chases : Doing::Follows), play(a, Move::Run);
            if (a.target) a.chasing = std::max(a.chasing, m_pace.ticks(60));
        }
    }
    const float along = flies ? std::min(a.leap_speed, a.leap_left) : 0.0f;
    a.leap_left -= along;
    a.body.move(ahead(a.body.heading) * along + kUp * (z - a.body.at.z), field);
    return true;
}

// State 7, and agent_tick's bobbing.
void Agents::hover(Agent& a, const Master& master, Field& field) {
    const Vec place = m_places[static_cast<std::size_t>(a.slot)];
    Vec left = place - a.body.at;
    const float away = length(left), from_hero = length(a.body.at - master.at);
    float gain = 0.00111111114f, most = 0.166666672f * 60.0f;
    if (from_hero * from_hero <= 40.0f) {
        gain = m_random.between(0.5f, 1.0f) * 0.000277777785f;
        most = m_random.between(3.0f, 6.0f);
    }
    a.drift = std::min(a.drift, away);
    a.drift = std::clamp(a.drift + m_pace.gravity(gain) * away - gain * a.drift, 0.0f, std::min(m_pace.a_tick(most), away));
    const Vec step = unit(left, {}) * a.drift;
    Contact wall;
    // Far behind it goes through walls, as in RAC3.
    if (from_hero > 10.0f || a.drift <= 0.0f || !field.wall(a.body.at, a.body.at + unit(left, {}) * (a.drift + 0.2f), wall)) a.body.at = a.body.at + step;
    a.bob = std::remainder(a.bob + a.bobs, 2.0f * kPi);
    a.body.at.z += std::sin(a.bob) * m_pace.a_tick(m_random.between(0.15f, 0.45f));
    if (a.aims_at) {
        a.body.face(a.aims_at_place);
    } else if (away < 0.1f || a.drift <= 0.0f) {
        a.body.face_as_hero(a.body.at + master.forward);
    } else {
        a.body.face(place);
    }
    if (m_shared > 0) return;
    // Out of ammo they come down ahead of where they are, and walk from there.
    const Vec over = a.body.at + Vec{master.forward.x, master.forward.y, 0.0f} * 5.0f;
    Contact ground;
    a.drop_to = field.wall(a.body.at, over - kUp * 10.0f, ground) ? ground.point : master.at;
    a.slot = -1, a.drift = 0.0f;
    start(a, Doing::Drops);
}

// State 8.
void Agents::drop(Agent& a, Field&) {
    const Vec left = a.drop_to - a.body.at;
    const float away = length(left), gain = 0.00111111114f;
    a.drift = std::clamp(a.drift + m_pace.gravity(gain) * away - gain * a.drift, 0.0f, std::min(m_pace.a_tick(m_random.between(3.0f, 4.0f)), away));
    a.body.at = a.body.at + unit(left, {}) * a.drift;
    if (away > 0.2f && a.drift > 0.0f) return;
    a.body.place(a.body.at, a.body.heading);
    start(a, Doing::Follows), play(a, Move::Run);
}

// The second half of agent_tick.
void Agents::shoot(Agent& a, const Balance& balance, Field& field) {
    a.aims_at = {};
    const bool guns = a.level >= 1 && a.level <= 3 && (a.ammo > 0 || m_shared > 0);
    const bool rockets = a.level >= 4 && m_shared > 0 && a.doing == Doing::Hovers;
    if (!guns && !rockets) return;
    const Foe* foe = nearest(a.body.at, kShootRange, 0.0f, kShootHeading, false, field.foes());
    if (foe == nullptr) return;
    a.aims_at = foe->target, a.aims_at_place = foe->place;
    if (a.wait > 0 && --a.wait > 0) return;
    if (a.doing == Doing::Appears || a.move == Move::Fall) return;
    const Parts::Part muzzle = guns ? Parts::Gun : m_random.coin() ? Parts::LeftRocket : Parts::RightRocket;
    const Vec from = part(a, muzzle);
    if (!field.clear(from, foe->aim, foe->target)) return;
    const float damage = balance.damage[a.level];
    if (guns) {
        m_shots.bullet(from, foe->aim, a.level, damage * balance.bullet);
        field.noise(Noise::Bullet, from);
        a.wait = m_pace.ticks(a.level == 1 ? 30 : 15);
        --(a.level == 3 ? m_shared : a.ammo);
    } else {
        m_shots.rocket(from, foe->aim - from, foe->target, foe->aim, damage * balance.rocket);
        field.noise(Noise::Rocket, from);
        a.wait = m_pace.ticks(m_random.whole(80, 120));
        --m_shared;
    }
}

// agent_end, with the comet RAC3 makes of V2's to V4's just before.
void Agents::blow_up(const Agent& a, const Balance& balance, const Master& master, Field& field) {
    const float damage = balance.damage[a.level];
    m_events.push_back({AgentEvent::Kind::Ends, a.body.at, a.level});
    if (a.level >= 4) {
        m_shots.dread(a.body.at, damage);
        field.noise(Noise::Burst, a.body.at);
    } else if (a.level >= 1) {
        m_shots.comet(a.body.at, master.forward, damage);
    } else {
        field.hurt(a.body.at, 2.0f, -1, damage, kUp);
        field.noise(Noise::Burst, a.body.at);
    }
}

}  // namespace rac3::agents_of_doom
