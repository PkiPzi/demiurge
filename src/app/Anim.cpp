#include "app/Anim.hpp"

#include <algorithm>
#include <cmath>

#include "app/Sprites.hpp"
#include "app/PixelBuildings.hpp"
#include "app/PxDraw.hpp"

namespace dm {
namespace {

enum { P_DUST, P_FOOT, P_RING, P_SPARK, P_WISP, P_DROP, P_SMOKE, P_CHIP };
constexpr float G = 44.f;       // gravity for falling creatures and flying specks, tiles per second squared
constexpr size_t MAX_PARTS = 1800;

float easeOutBack(float t) {
    const float c1 = 1.70158f, c3 = c1 + 1.f, u = t - 1.f;
    return 1.f + c3 * u * u * u + c1 * u * u;
}
ImU32 tileCol(int t, float lighten, int a) {
    const TileDef& d = kTiles[std::clamp(t, 0, int(T_COUNT) - 1)];
    auto ch = [&](int v) { return int(std::min(255.f, float(v) + (255.f - float(v)) * lighten)); };
    return IM_COL32(ch(d.r), ch(d.g), ch(d.b), a);
}
bool softGround(int t) { return t == T_SAND || t == T_DESERT || t == T_SNOW || t == T_TUNDRA || t == T_ASH || t == T_SWAMP; }

} // namespace

void Anim::reset() {
    m_.clear(), pendingDrop_.clear(), parts_.clear(), ghosts.clear();
    warm_ = false, lastTick_ = -1;
}

void Anim::add(const Part& p) {
    if (parts_.size() < MAX_PARTS) parts_.push_back(p);
}

void Anim::begin(World& w, double now, float dt, float camX, float camY, float zoom, ImVec2 disp) {
    w_ = &w, now_ = now, dt_ = std::clamp(dt, 0.0005f, 0.1f), camX_ = camX, camY_ = camY, zoom_ = zoom, disp_ = disp;
    ++frame_;
    if (w.tick != lastTick_) { // how long a tick lasts on the wall clock, so creatures glide between ticks instead of stepping
        if (lastTick_ >= 0 && w.tick - lastTick_ <= 4 && now > lastTickTime_) tickDur_ = lerp(tickDur_, float(std::min(0.12, now - lastTickTime_)) / float(w.tick - lastTick_), 0.25f);
        lastTick_ = w.tick, lastTickTime_ = now;
    }
    if (!warm_ && frame_ > 6) warm_ = true;
    budget_ = quality >= 2 ? 400 : 120;
    if (pendingDrop_.size() > 4096) pendingDrop_.clear();
    // the particles move on the wall clock
    for (size_t i = 0; i < parts_.size();) {
        Part& p = parts_[i];
        p.life -= dt_;
        if (p.life <= 0.f) { parts_[i] = parts_.back(), parts_.pop_back(); continue; }
        p.x += p.vx * dt_, p.y += p.vy * dt_;
        if (p.kind == P_SPARK || p.kind == P_DROP || p.kind == P_CHIP) {
            p.vz -= (p.kind == P_SPARK ? G * 0.25f : G * 0.5f) * dt_;
            p.z += p.vz * dt_;
            if (p.z < 0.f && p.kind != P_SPARK) { parts_[i] = parts_.back(), parts_.pop_back(); continue; }
        } else if (p.kind == P_WISP || p.kind == P_SMOKE)
            p.z += p.vz * dt_, p.x += std::sin(float(now) * 3.f + p.aux) * 0.12f * dt_;
        ++i;
    }
}

void Anim::drop(uint32_t id, bool sparkle) {
    if (on) pendingDrop_[id] = sparkle;
}
void Anim::hold(uint32_t id) {
    auto it = m_.find(id);
    if (it != m_.end()) it->second.heldFrame = frame_, it->second.dropping = false, it->second.landedFx = true;
}
void Anim::release(uint32_t id) {
    auto it = m_.find(id);
    if (it == m_.end() || !on) return;
    St& a = it->second;
    if (a.z > 0.05f) a.dropping = true, a.vz = 0, a.bounces = 1, a.landedFx = false, a.sparkle = false;
}

void Anim::landing(St& a, const Creature& c) {
    a.landedFx = true;
    a.sq = std::clamp(-a.vz * 0.09f, 0.25f, 0.62f), a.sqv = 0;
    if (quality < 1) return;
    const int n = 5;
    for (int i = 0; i < n; ++i) { // a ring of dust puffs rolling outward
        const float ang = float(i) / float(n) * TAU + rnd();
        add({c.x, c.y + a.radT * 0.9f, 0.f, std::cos(ang) * (0.8f + rnd()), std::sin(ang) * 0.35f * (0.8f + rnd()), 0.f, 0.5f, 0.5f, a.radT * 0.55f, 0.f, tileCol(w_->at(c.x, c.y), 0.35f, 150), P_DUST});
    }
    if (a.sparkle)
        for (int i = 0; i < 14; ++i) {
            const float ang = rnd() * TAU, sp = 1.5f + rnd() * 3.f;
            add({c.x, c.y + a.radT * 0.5f, a.radT * 0.6f, std::cos(ang) * sp, std::sin(ang) * sp * 0.5f, 2.f + rnd() * 3.f, 0.7f + rnd() * 0.4f, 1.f, a.radT * (0.07f + 0.07f * rnd()), rnd() * 6.f, IM_COL32(255, 240, 150, 255), P_SPARK});
        }
}

void Anim::footfall(St& a, const Creature& c, bool inWater) {
    if (quality < 2 || zoom_ < 9.f || budget_ <= 0 || a.radT * zoom_ < 5.f) return;
    const KindDef& kd = w_->kinds[c.kind];
    if (kd.flying || kd.aquatic || motionOf(c.kind) != M_WALK) return;
    --budget_;
    const float fx = a.cx, fy = a.cy + a.radT * 0.85f;
    if (inWater) {
        for (int i = 0; i < 3; ++i)
            add({fx + (rnd() - 0.5f) * a.radT, fy, 0.f, (rnd() - 0.5f) * 1.2f, (rnd() - 0.5f) * 0.3f, 1.8f + rnd() * 1.5f, 0.6f, 0.6f, a.radT * 0.1f, 0.f, IM_COL32(220, 240, 255, 230), P_DROP});
        return;
    }
    const int t = w_->at(c.x, c.y);
    if (softGround(t)) { // footprints, left and right of the line of travel
        const float side = (a.step & 1) ? 1.f : -1.f;
        const TileDef& td = kTiles[std::clamp(t, 0, int(T_COUNT) - 1)];
        add({fx - a.hy * side * a.radT * 0.25f, fy + a.hx * side * a.radT * 0.25f, 0.f, 0.f, 0.f, 0.f, 7.f, 7.f, a.radT * 0.17f, 0.f, IM_COL32(int(td.r * 0.62f), int(td.g * 0.62f), int(td.b * 0.62f), 255), P_FOOT});
    }
    if (a.stride > 0.7f && rnd() < 0.55f)
        add({fx, fy, 0.f, -a.hx * 0.5f + (rnd() - 0.5f) * 0.4f, -a.hy * 0.2f - 0.1f, 0.f, 0.45f, 0.45f, a.radT * 0.3f, 0.f, tileCol(t, 0.4f, 120), P_DUST});
}

void Anim::fx(World& w, const Fx& f) {
    if (!on || f.type != FX_HIT || quality < 1) return;
    static int perFrame = 0;
    static uint32_t lastFrame = 0;
    if (lastFrame != frame_) lastFrame = frame_, perFrame = 0;
    if (++perFrame > 8) return;
    Creature* victim = w.nearest(f.x, f.y, 0.4f);
    const float vx = victim ? victim->x : f.x, vy = victim ? victim->y : f.y;
    const Creature* best = nullptr;
    float bd = 4.8f;
    for (const Creature& c : w.cr) { // the attacker is whoever nearby is heading for the victim
        if (victim && c.id == victim->id) continue;
        const float d = (c.x - vx) * (c.x - vx) + (c.y - vy) * (c.y - vy);
        if (d < bd && (c.tx - vx) * (c.tx - vx) + (c.ty - vy) * (c.ty - vy) < 1.f) bd = d, best = &c;
    }
    if (best) {
        auto it = m_.find(best->id);
        if (it != m_.end()) it->second.lungeT = now_, it->second.lungeDir = vx >= best->x ? 1.f : -1.f;
    }
    if (victim) {
        auto it = m_.find(victim->id);
        const float dir = best ? (victim->x >= best->x ? 1.f : -1.f) : (rnd() < 0.5f ? 1.f : -1.f);
        if (it != m_.end()) it->second.kx += dir * 0.1f, it->second.hitT = now_;
    }
    for (int i = 0; i < 4; ++i) {
        const float ang = rnd() * TAU, sp = 1.f + rnd() * 2.f;
        add({vx, vy, 0.25f, std::cos(ang) * sp, std::sin(ang) * sp * 0.4f, 1.5f + rnd() * 2.f, 0.35f, 0.35f, 0.07f, 0.f, IM_COL32(255, 230, 150, 255), P_SPARK});
    }
}

void Anim::burst(int kind, float x, float y, float r) {
    if (!on || quality < 1) return;
    switch (kind) {
        case B_SPARKLE:
            for (int i = 0; i < 12; ++i) { const float ang = rnd() * TAU, sp = 1.f + rnd() * 2.5f; add({x, y, 0.3f, std::cos(ang) * sp, std::sin(ang) * sp * 0.5f, 1.5f + rnd() * 2.f, 0.7f, 1.f, r * 0.1f, rnd() * 6.f, IM_COL32(255, 240, 150, 255), P_SPARK}); }
            break;
        case B_RING: add({x, y, 0.f, 0.f, 0.f, 0.f, 1.2f, 1.2f, r, 0.f, IM_COL32(230, 245, 255, 255), P_RING}); break;
        case B_POOF:
            for (int i = 0; i < 6; ++i) { const float ang = rnd() * TAU; add({x, y, 0.1f, std::cos(ang) * 0.5f, std::sin(ang) * 0.2f, 0.3f + rnd() * 0.4f, 0.8f, 0.8f, r * (0.3f + 0.3f * rnd()), rnd() * 6.f, IM_COL32(210, 210, 220, 160), P_SMOKE}); }
            break;
        case B_CHIPS:
            for (int i = 0; i < 4; ++i) add({x, y, 0.2f, (rnd() - 0.5f) * 2.f, (rnd() - 0.5f) * 0.6f, 1.5f + rnd() * 1.5f, 0.5f, 0.5f, r * 0.12f, 0.f, IM_COL32(150, 110, 70, 255), P_CHIP});
            break;
        default: break;
    }
}

void Anim::pose(const Creature& c, const World& w, float radT, ImU32 trimRaw, Out& o) {
    const KindDef& kd = w.kinds[c.kind];
    St& a = m_[c.id];
    const double now = now_;
    const float dt = dt_, rn = spriteRnd(c.id);
    if (!a.init) {
        a.init = true;
        a.cx = a.fx = a.tx = c.x, a.cy = a.fy = a.ty = c.y, a.t0 = now;
        a.face = a.faceT = c.tx < c.x ? -1.f : 1.f;
        a.hp = c.hp, a.nextBlink = now + 0.5 + 4.0 * rn, a.nextLook = now + 3.0 + 9.0 * rn;
        if (auto pd = pendingDrop_.find(c.id); pd != pendingDrop_.end()) {
            a.dropping = true, a.sparkle = pd->second, a.z = std::clamp(170.f / zoom_, 1.5f, 6.f) * (0.8f + 0.4f * rnd()), a.vz = 0, a.bounces = 0;
            pendingDrop_.erase(pd);
        } else if (warm_ && on && c.age * float(YEAR) < 30.f)
            a.born = now;
    }
    a.seen = frame_, a.kind = c.kind, a.radT = radT, a.trim = trimRaw;
    const bool held = a.heldFrame == frame_;
    // --- position: glide from where it was drawn to where the simulation now has it, over one tick
    const float px = a.cx, py = a.cy;
    if (c.x != a.tx || c.y != a.ty) {
        if (quality < 1 || held || std::hypot(c.x - a.tx, c.y - a.ty) > 2.5f) a.cx = a.fx = a.tx = c.x, a.cy = a.fy = a.ty = c.y;
        else a.fx = a.cx, a.fy = a.cy, a.tx = c.x, a.ty = c.y;
        a.t0 = now;
    }
    if (a.fx != a.tx || a.fy != a.ty) {
        const float u = clamp01(float(now - a.t0) / std::max(0.008f, tickDur_));
        a.cx = lerp(a.fx, a.tx, u), a.cy = lerp(a.fy, a.ty, u);
    }
    const float d = std::hypot(a.cx - px, a.cy - py);
    a.spd = lerp(a.spd, d / dt, 1.f - std::exp(-dt * 10.f));
    const bool moving = a.spd > 0.35f && !c.frozen && !held && !a.dropping;
    if (d > 1e-5f) a.hx = (a.cx - px) / d, a.hy = (a.cy - py) / d;
    a.stride = moving ? clampf(a.spd / std::max(0.5f, kd.speed * 30.f), 0.35f, 1.f) : lerp(a.stride, 0.f, 0.2f);
    if (moving) a.phase += std::min(d / std::max(0.3f, radT * 1.7f) * PI, 31.f * dt);
    else if (held || a.dropping) a.phase += 14.f * dt;
    // --- facing, with a quick turn, and the odd look around when idle
    if (moving && std::fabs(a.hx) > 0.25f) a.faceT = a.hx > 0 ? 1.f : -1.f;
    else if (held && std::fabs(a.heldVx) > 1.5f) a.faceT = a.heldVx > 0 ? 1.f : -1.f;
    else if (!moving && !held && now > a.nextLook) a.faceT = -a.faceT, a.nextLook = now + 4.0 + 9.0 * rnd();
    a.face += clampf(a.faceT - a.face, -11.f * dt, 11.f * dt);

    AnimPose po;
    po.moving = moving || held || a.dropping;
    po.phase = a.phase;
    po.stride = held || a.dropping ? 1.f : a.stride;
    ambientPose(po, c.kind, float(now), rn, SpriteAtlas::instance().hasFrames(c.kind));
    // --- blinking, sleeping
    const bool asleep = c.st[ST_SLEEP] > 0;
    if (now > a.nextBlink) a.blinkUntil = now + 0.14, a.nextBlink = now + 2.2 + 4.5 * rnd();
    po.blink = asleep || now < a.blinkUntil;
    if (asleep) po.sy *= 1.f + 0.03f * std::sin(float(now) * 1.6f + rn * 9.f);
    float dx = 0, rot = 0, sx = 1, sy = 1, lift = 0, flash = 0;
    const float face = a.face >= 0 ? 1.f : -1.f;
    // --- the Hand and the drop from the sky
    if (held) {
        a.z += (0.95f - a.z) * std::min(1.f, dt * 14.f);
        a.heldVx = lerp(a.heldVx, (a.cx - px) / dt, std::min(1.f, dt * 8.f));
        rot += clampf(a.heldVx * 0.035f, -0.45f, 0.45f) + 0.09f * std::sin(float(now) * 9.f);
    } else if (a.dropping) {
        a.vz -= G * dt, a.z += a.vz * dt;
        if (a.z <= 0.f) {
            a.z = 0;
            if (!a.landedFx) landing(a, c), a.landedFx = a.bounces >= 2;
            if (-a.vz > 3.f && a.bounces < 2) a.vz = -a.vz * 0.3f, ++a.bounces, a.sq = 0.4f, a.landedFx = a.bounces >= 2 ? true : a.landedFx;
            else a.dropping = false, a.vz = 0;
            if (a.dropping) a.sq = clampf(a.vz * 0.05f, 0.1f, 0.3f);
        }
    } else
        a.z = 0;
    if (std::fabs(a.sq) > 0.002f || std::fabs(a.sqv) > 0.002f) {
        a.sqv += (-a.sq * 300.f - a.sqv * 14.f) * dt, a.sq += a.sqv * dt;
        sy -= 0.4f * a.sq, sx += 0.3f * a.sq;
    }
    lift = a.z / std::max(0.1f, radT);
    po.shadow = 1.f / (1.f + 0.45f * a.z);
    // --- hurt: a flash and a shove
    const float mh = w.maxHp(c);
    if (c.hp < a.hp - std::max(0.8f, mh * 0.03f)) {
        a.hitT = now;
        if (a.kx == 0.f) a.kx = (rnd() < 0.5f ? 0.07f : -0.07f);
        if (quality >= 1)
            for (int i = 0; i < 3; ++i) {
                const float ang = rnd() * TAU, sp = 1.f + rnd() * 1.5f;
                add({a.cx, a.cy, radT * 0.7f, std::cos(ang) * sp, std::sin(ang) * sp * 0.4f, 1.f + rnd() * 2.f, 0.3f, 0.3f, radT * 0.12f, 0.f, IM_COL32(255, 235, 170, 255), P_SPARK});
            }
    }
    a.hp = c.hp;
    flash = std::max(flash, float(1.0 - (now - a.hitT) / 0.16));
    if (flash > 0.f) sy *= 0.93f, sx *= 1.05f;
    a.kx *= std::exp(-dt * 9.f), a.ky *= std::exp(-dt * 9.f);
    // --- a lunge: an attack
    const float lu = float((now - a.lungeT) / 0.3);
    if (lu >= 0.f && lu < 1.f) {
        const float l = std::sin(lu * PI);
        dx += a.lungeDir * 0.55f * l;
        rot += a.lungeDir * 0.14f * l, sx += 0.1f * l;
        if (isFolk(c.kind) || c.kind == K_UNDEAD) po.act = lu;
    }
    // --- work: a villager standing at a field, a tree or a mine swings the tool
    if (!moving && !held && !a.dropping && isFolk(c.kind) && c.village && c.age >= kd.adultAge && (c.job == J_FOOD || c.job == J_WOOD || c.job == J_STONE) && po.act < 0.f) {
        bool near = false;
        const int ix = int(c.x), iy = int(c.y);
        for (int yy = iy - 1; yy <= iy + 1 && !near; ++yy)
            for (int xx = ix - 1; xx <= ix + 1; ++xx) {
                if (!w.in(xx, yy)) continue;
                const int i = w.idx(xx, yy);
                near |= c.job == J_FOOD ? w.bld[i] == B_FARM : c.job == J_WOOD ? w.tile[i] == T_FOREST : (w.bld[i] == B_MINE || w.tile[i] == T_HILL || w.tile[i] == T_MOUNTAIN);
            }
        if (near) {
            po.act = std::fmod(float(now) * 1.7f + rn, 1.f);
            if (a.lastAct < 0.62f && po.act >= 0.62f && zoom_ >= 10.f) burst(c.job == J_STONE ? B_SPARKLE : B_CHIPS, a.cx + 0.25f * face, a.cy + radT * 0.5f, radT);
            a.lastAct = po.act;
            sy -= 0.03f * std::sin(po.act * TAU);
        } else
            a.lastAct = 0;
    }
    // --- a grazer with its head down
    if (!moving && !held && !a.dropping && kd.diet == D_GRAZER && !isFolk(c.kind) && !asleep && po.act < 0.f) {
        const int t = w.at(c.x, c.y);
        if ((t == T_GRASS || t == T_HILL || t == T_FOREST) && std::fmod(float(now) / 10.f + rn * 3.f, 1.f) < 0.4f) rot += face * (0.1f + 0.05f * std::sin(float(now) * 5.f));
    }
    // --- birth pop-in
    float alpha = 1.f;
    if (a.born > 0) {
        const float p = float((now - a.born) / 0.45);
        if (p >= 1.f) a.born = -9;
        else {
            const float e = std::max(0.05f, easeOutBack(clamp01(p)));
            sx *= e, sy *= e, alpha = clamp01(p * 3.f);
        }
    }
    // --- water: wading and swimming
    const int tile = w.at(c.x, c.y);
    const bool inWater = tile <= T_WATER && !kd.aquatic && !kd.flying && !c.sail;
    const float sinkT = inWater ? (tile == T_DEEP ? 0.32f : 0.16f) : 0.f;
    a.sink = lerp(a.sink, sinkT, std::min(1.f, dt * 8.f));
    po.sink = a.sink > 0.01f ? a.sink : 0.f;
    if (inWater && zoom_ >= 7.f && quality >= 1 && now > a.nextRing && a.z <= 0.f) {
        a.nextRing = now + (moving ? 0.35 : 1.1);
        add({a.cx, a.cy + radT * 0.85f, 0.f, 0.f, 0.f, 0.f, 1.0f, 1.0f, radT * 1.3f, 0.f, IM_COL32(235, 247, 255, 255), P_RING});
    }
    if (moving) {
        const int stepNow = int(std::floor(a.phase / PI));
        if (stepNow != a.step) a.step = stepNow, footfall(a, c, inWater);
    }
    po.dx = dx, po.rot = po.rot + rot, po.sx *= sx, po.sy *= sy, po.lift = lift, po.flash = clamp01(flash), po.alpha = alpha;
    o.x = a.cx + a.kx, o.y = a.cy + a.ky, o.face = a.face, o.pose = po;
}

bool Anim::alive(uint32_t id) const {
    const auto& cr = w_->cr;
    if (std::is_sorted(cr.begin(), cr.end(), [](const Creature& x, const Creature& y) { return x.id < y.id; })) {
        auto it = std::lower_bound(cr.begin(), cr.end(), id, [](const Creature& x, uint32_t v) { return x.id < v; });
        return it != cr.end() && it->id == id;
    }
    for (const Creature& c : cr)
        if (c.id == id) return true;
    return false;
}

void Anim::end(World& w) {
    w_ = &w;
    const bool sweep = frame_ % 60 == 0;
    bool checked = false;
    for (auto it = m_.begin(); it != m_.end();) {
        St& a = it->second;
        if (a.seen != frame_) {
            if (on && warm_ && a.seen == frame_ - 1 && ghosts.size() < 150 && (checked || (checked = true)) && !alive(it->first)) {
                ghosts.push_back({a.kind, it->first, a.cx, a.cy, a.radT, a.face >= 0 ? 1.f : -1.f, a.trim, now_});
                const bool folk = isFolk(a.kind);
                if (quality >= 1 && a.radT * zoom_ >= 4.f)
                    add({a.cx, a.cy - a.radT * 0.5f, 0.3f, 0.f, 0.f, 0.9f, 1.6f, 1.6f, a.radT * 0.5f * (folk ? 1.f : 0.6f), float(it->first), folk ? IM_COL32(210, 235, 255, 200) : IM_COL32(200, 200, 210, 150), P_WISP});
            }
            if (sweep && frame_ - a.seen > 240) { it = m_.erase(it); continue; }
        }
        ++it;
    }
    ghosts.erase(std::remove_if(ghosts.begin(), ghosts.end(), [&](const Ghost& g) { return now_ - g.t0 > 1.2; }), ghosts.end());
}

bool Anim::ghostPose(const Ghost& g, AnimPose& po, bool& live) const {
    const float t = float(now_ - g.t0);
    live = t < 1.2f;
    po = AnimPose();
    const Motion mo = motionOf(g.kind);
    const bool poof = mo != M_WALK || g.kind == K_UNDEAD || g.kind == K_UFO || g.kind == K_NECROMANCER;
    po.flash = clamp01(1.f - t / 0.18f);
    if (poof) {
        const float u = clamp01(t / 0.5f);
        po.sx = po.sy = 1.f + 0.25f * std::sin(u * PI) - 0.6f * u, po.alpha = 1.f - u;
    } else {
        const float u = clamp01(t / 0.35f);
        po.rot = g.face * (PI * 0.5f) * easeOutBack(u), po.sy = 1.f - 0.08f * u, po.alpha = 1.f - smoothstep(0.5f, 1.1f, t);
        po.dx = 0.15f * u * g.face;
    }
    po.shadow = po.alpha;
    return live;
}

void Anim::drawGround(ImDrawList* dl, const float* nt) {
    for (const Part& p : parts_) {
        if (p.kind != P_FOOT && p.kind != P_RING) continue;
        const ImVec2 s = toScreen(p.x, p.y);
        if (s.x < -50 || s.y < -50 || s.x > disp_.x + 50 || s.y > disp_.y + 50) continue;
        const float u = 1.f - p.life / p.max;
        if (p.kind == P_FOOT) {
            const float a = clamp01((1.f - u) * 3.f) * 0.55f;
            px::ellipse(dl, s, {std::max(1.2f, p.size * zoom_), std::max(0.9f, p.size * zoom_ * 0.7f)}, IM_COL32(int(((p.col >> 0) & 255) * nt[0]), int(((p.col >> 8) & 255) * nt[1]), int(((p.col >> 16) & 255) * nt[2]), int(255 * a)));
        } else {
            const float r = p.size * zoom_ * (0.3f + 0.9f * u);
            px::ellipseRing(dl, s, {r, r * 0.42f}, IM_COL32(235, 247, 255, int(170 * (1.f - u) * (1.f - u))), 0, 0, std::max(1.f, zoom_ * 0.04f));
        }
    }
}

void Anim::drawAir(ImDrawList* dl, const float* nt) {
    const ImU32 night = 0;
    (void)night;
    for (const Part& p : parts_) {
        if (p.kind == P_FOOT || p.kind == P_RING) continue;
        const ImVec2 s0 = toScreen(p.x, p.y);
        const ImVec2 s(s0.x, s0.y - p.z * zoom_);
        if (s.x < -50 || s.y < -50 || s.x > disp_.x + 50 || s.y > disp_.y + 50) continue;
        const float u = 1.f - p.life / p.max;
        const int ca = int((p.col >> 24) & 255);
        auto col = [&](float a) { return IM_COL32(int(((p.col >> 0) & 255) * nt[0]), int(((p.col >> 8) & 255) * nt[1]), int(((p.col >> 16) & 255) * nt[2]), int(ca * clamp01(a))); };
        const float r = std::max(1.2f, p.size * zoom_);
        switch (p.kind) {
            case P_DUST: px::disc(dl, s, r * (0.5f + u), col((1.f - u) * (1.f - u))); break;
            case P_SMOKE: PixelBuildings::instance().drawBox(dl, "b_puff_" + std::to_string(int(std::fabs(p.vx * 9973.f + p.vy * 7919.f + p.max * 101.f)) & 3), s, std::max(6.f, r * (0.6f + 1.2f * u) * 3.4f), col(1.f - u)); break;
            case P_SPARK: {
                const float tw = 0.6f + 0.4f * std::sin(u * 20.f + p.aux);
                px::ngon(dl, s, r * tw * (1.f - 0.5f * u), col(1.f - u * u), 4);
                break;
            }
            case P_DROP: px::disc(dl, s, std::max(1.2f, r), col(0.9f)); break;
            case P_CHIP: dl->AddRectFilled({s.x - r, s.y - r}, {s.x + r, s.y + r}, col(1.f - u)); break;
            case P_WISP:
                for (int k = 0; k < 4; ++k) { // a soul rising in a wobbling line, its tail fading
                    const float v = float(k) * 0.07f;
                    px::disc(dl, {s.x - std::sin((float(now_) - v) * 3.f + p.aux) * zoom_ * 0.06f, s.y + v * zoom_ * 1.4f}, r * (1.f - 0.18f * float(k)), col((1.f - u) * (1.f - 0.22f * float(k))));
                }
                break;
            default: break;
        }
    }
}

} // namespace dm
