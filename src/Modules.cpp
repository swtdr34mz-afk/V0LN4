/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
#include "Modules.h"
#include <cmath>
#include <algorithm>

namespace v0
{
static constexpr float PI = juce::MathConstants<float>::pi;

static juce::String db(float v) { return (v >= 0 ? "+" : juce::String(juce::CharPointer_UTF8("\xe2\x88\x92"))) + juce::String(std::abs(v), 1); }

/* ---------------------------------------------------------------------------- construction --- */
const char *Construct::formName(int f)
{
    static const char *n[] = { "TOWER", "SPHERE", "LATTICE", "GYROSCOPE", "SURFACE", "BURST", "CHAIN", "MAST" };
    return n[juce::jlimit(0, NFORMS - 1, f)];
}
const char *Construct::formCyrillic(int f)
{
    static const char *n[] = { "БАШНЯ", "СФЕРА", "РЕШЁТКА", "ГИРОСКОП", "ПОВЕРХНОСТЬ", "ВЗРЫВ", "ЦЕПЬ", "МАЧТА" };
    return n[juce::jlimit(0, NFORMS - 1, f)];
}

Construct::Construct(int seed) : rnd(seed * 977 + 11)
{
    nodes.resize(N);
    for (int i = 0; i < N; i++) {
        auto &n = nodes[(size_t)i];
        n = {};
        n.band = (i * 5 + seed) % 6;
        n.kind = i % 5 == 0 ? 'c' : i % 3 == 0 ? 'k' : 's';
        n.phase = (float)i * 2.39996f;
    }
    form = (seed * 3) % NFORMS;
    build(form, 1.0f);
    for (auto &n : nodes) { n.px = n.tx; n.py = n.ty; n.pz = n.tz; }
    edgesOld = edgesNew;
    morph = 1.0;
    angle = rnd.nextFloat() * 2 * PI;
}

/* a new form: every node's target, the edges, the hubs and their rays - with a variation of its own each time */
void Construct::build(int f, float speed)
{
    std::vector<std::array<float, 3>> p((size_t)N);
    std::vector<Edge> e;
    const float twist = 0.6f + rnd.nextFloat() * 1.4f, stretch = 0.75f + rnd.nextFloat() * 0.6f, skew = (rnd.nextFloat() - 0.5f) * 0.8f;
    auto chainEdges = [&](int step, int from, int to, bool prim) { for (int i = from; i + step < to; i++) e.push_back({ i, i + step, prim }); };
    switch (f) {
        case 0: {   /* Tatlin's tower: a double spiral narrowing upwards, leaning */
            for (int i = 0; i < N; i++) {
                float t = (float)i / (N - 1), a = t * 2 * PI * 2.2f * twist + (i % 2) * PI;
                float r = 0.95f * (1.0f - 0.7f * t);
                p[(size_t)i] = { std::cos(a) * r + skew * t, 1.1f - 2.3f * t * stretch * 0.9f, std::sin(a) * r };
                p[(size_t)i][1] = -1.05f + 2.2f * t;
            }
            chainEdges(2, 0, N, true);
            for (int i = 0; i + 1 < N; i += 4) e.push_back({ i, i + 1, false });
            break;
        }
        case 1: {   /* a sphere (golden spiral), squeezed */
            for (int i = 0; i < N; i++) {
                float y = 1.0f - 2.0f * (i + 0.5f) / N, r = std::sqrt(1 - y * y), a = i * 2.39996f * twist;
                p[(size_t)i] = { std::cos(a) * r, y * stretch, std::sin(a) * r };
            }
            break;   /* edges: the nearest neighbours, below */
        }
        case 2: {   /* a lattice 4 x 4 x 3, sheared */
            for (int i = 0; i < N; i++) {
                int x = i % 4, z = (i / 4) % 4, y = i / 16;
                p[(size_t)i] = { (x - 1.5f) * 0.55f + skew * (y - 1) * 0.4f, (y - 1) * 0.75f * stretch, (z - 1.5f) * 0.55f };
            }
            for (int i = 0; i < N; i++) {
                int x = i % 4, z = (i / 4) % 4, y = i / 16;
                if (x < 3) e.push_back({ i, i + 1, false });
                if (z < 3) e.push_back({ i, i + 4, false });
                if (y < 2) e.push_back({ i, i + 16, true });
            }
            break;
        }
        case 3: {   /* a gyroscope: three rings at angles, a hub in the middle */
            for (int i = 0; i < N; i++) {
                int ring = i / 16, k = i % 16;
                float a = k / 16.0f * 2 * PI, r = 0.95f - ring * 0.12f;
                float x = std::cos(a) * r, y = std::sin(a) * r, z = 0;
                float ta = ring * (PI / 3.0f) * twist;
                if (ring == 1) { float t2 = y * std::cos(ta) - z * std::sin(ta); z = y * std::sin(ta) + z * std::cos(ta); y = t2; std::swap(x, z); }
                if (ring == 2) { float t2 = x * std::cos(ta) - z * std::sin(ta); z = x * std::sin(ta) + z * std::cos(ta); x = t2; std::swap(y, z); }
                p[(size_t)i] = { x, y * stretch, z };
            }
            for (int ring = 0; ring < 3; ring++)
                for (int k = 0; k < 16; k++) e.push_back({ ring * 16 + k, ring * 16 + (k + 1) % 16, true });
            for (int ring = 0; ring < 3; ring++) e.push_back({ ring * 16, ((ring + 1) % 3) * 16 + 8, false });
            break;
        }
        case 4: {   /* a rolling surface: 8 x 6, waves through it */
            for (int i = 0; i < N; i++) {
                int x = i % 8, z = i / 8;
                float fx = (x - 3.5f) / 3.5f, fz = (z - 2.5f) / 2.5f;
                p[(size_t)i] = { fx * 1.05f, std::sin(fx * 3 * twist + fz * 2) * 0.35f * stretch + skew * fz * 0.4f, fz * 0.8f };
            }
            for (int i = 0; i < N; i++) {
                if (i % 8 < 7) e.push_back({ i, i + 1, (i / 8) % 2 == 0 });
                if (i + 8 < N) e.push_back({ i, i + 8, false });
            }
            break;
        }
        case 5: {   /* a burst: eight spikes out of one centre */
            for (int i = 0; i < N; i++) {
                int s = i / 6, k = i % 6;
                float a = s / 8.0f * 2 * PI + skew, b = (s % 2 ? 0.5f : -0.5f) * twist;
                float r = 0.12f + k * 0.19f * stretch;
                p[(size_t)i] = { std::cos(a) * std::cos(b) * r, std::sin(b) * r, std::sin(a) * std::cos(b) * r };
            }
            for (int s = 0; s < 8; s++) {
                chainEdges(1, s * 6, s * 6 + 6, true);
                e.push_back({ s * 6, ((s + 1) % 8) * 6, false });
            }
            break;
        }
        case 6: {   /* a chain: a kinked walk through space */
            float x = 0, y = 0, z = 0, dx = 1, dy = 0, dz = 0;
            for (int i = 0; i < N; i++) {
                p[(size_t)i] = { x, y, z };
                if (i % 3 == 0) { dx = rnd.nextFloat() - 0.5f; dy = (rnd.nextFloat() - 0.5f) * stretch; dz = rnd.nextFloat() - 0.5f; }
                float l = std::sqrt(dx * dx + dy * dy + dz * dz) + 1e-4f;
                x += dx / l * 0.3f; y += dy / l * 0.3f; z += dz / l * 0.3f;
            }
            chainEdges(1, 0, N, true);
            for (int i = 0; i + 5 < N; i += 7) e.push_back({ i, i + 5, false });
            break;
        }
        default: {   /* the mast: a leaning mast, an arm, a chain, satellites */
            for (int i = 0; i < N; i++) {
                if (i < 10) p[(size_t)i] = { -0.25f + i * 0.06f + skew * 0.2f, -1.0f + i * 0.22f * stretch, 0.05f * i - 0.2f };
                else if (i < 17) p[(size_t)i] = { 0.1f + (i - 10) * 0.16f, 0.3f - (i - 10) * 0.05f, -0.35f + (i - 10) * 0.1f * twist };
                else if (i < 25) p[(size_t)i] = { -1.0f + (i - 17) * 0.11f, 0.25f + (i - 17) * 0.08f, 0.5f - (i - 17) * 0.05f };
                else {
                    float a = rnd.nextFloat() * 2 * PI, r = 0.6f + rnd.nextFloat() * 0.6f;
                    p[(size_t)i] = { std::cos(a) * r, (rnd.nextFloat() - 0.5f) * 1.8f, std::sin(a) * r };
                }
            }
            chainEdges(1, 0, 10, true);
            chainEdges(1, 10, 17, false);
            chainEdges(1, 17, 25, false);
            e.push_back({ 4, 10, true });
            e.push_back({ 24, 3, false });
            break;
        }
    }
    /* centred, as large as the others */
    float cx = 0, cy = 0, cz = 0, rmax = 1e-3f;
    for (auto &q : p) { cx += q[0]; cy += q[1]; cz += q[2]; }
    cx /= N; cy /= N; cz /= N;
    for (auto &q : p) { q[0] -= cx; q[1] -= cy; q[2] -= cz; rmax = juce::jmax(rmax, std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2])); }
    for (auto &q : p) for (auto &v : q) v *= 1.15f / rmax;
    if (e.empty() || f == 1) {   /* the nearest two neighbours */
        for (int i = 0; i < N; i++) {
            int b1 = -1, b2 = -1; float d1 = 1e9f, d2 = 1e9f;
            for (int j = 0; j < N; j++) {
                if (j == i) continue;
                float d = 0;
                for (int k = 0; k < 3; k++) d += (p[(size_t)i][(size_t)k] - p[(size_t)j][(size_t)k]) * (p[(size_t)i][(size_t)k] - p[(size_t)j][(size_t)k]);
                if (d < d1) { d2 = d1; b2 = b1; d1 = d; b1 = j; } else if (d < d2) { d2 = d; b2 = j; }
            }
            if (b1 > i) e.push_back({ i, b1, i % 4 == 0 });
            if (b2 > i) e.push_back({ i, b2, false });
        }
    }
    /* the targets, each node setting off a little after the one before (a wave through the structure) */
    for (int i = 0; i < N; i++) {
        auto &n = nodes[(size_t)i];
        n.tx = p[(size_t)i][0]; n.ty = p[(size_t)i][1]; n.tz = p[(size_t)i][2];
        n.delay = (float)i / N * 1.4f / speed;
    }
    edgesOld = edgesNew;
    edgesNew = e;
    /* the planes: a node and two of its neighbours (every other node), as far as they span something */
    faces.clear();
    {
        std::vector<std::vector<int>> adj((size_t)N);
        for (auto &ed : e) { adj[(size_t)ed.a].push_back(ed.b); adj[(size_t)ed.b].push_back(ed.a); }
        for (int i = 0; i < N; i += 2) {
            auto &a = adj[(size_t)i];
            if (a.size() >= 2) faces.push_back({ a[0], i, a[1], a[1] });
            if (a.size() >= 3 && i % 4 == 0) faces.push_back({ a[1], i, a[2], a[2] });
        }
    }
    /* the hubs: three nodes, each casting rays to nodes far from it */
    hubs = { rnd.nextInt(N), rnd.nextInt(N), rnd.nextInt(N) };
    rays.clear();
    for (int k = 0; k < 3; k++)
        for (int r = 0; r < 9; r++) rays.push_back({ hubs[(size_t)k], rnd.nextInt(N), (r + k * 2) % 6 });
    bubble = rnd.nextInt(N);
    form = f;
    changes++;
    morph = 0.0;
    since = 0.0;
}

/* the four characters: the axis it turns about, how fast and which way its nodes circle, its planes, its tilt */
struct Persona { float ax, ay, az, spin, faces, tilt; };
static const Persona personas[NSTY] = { { 0.0f, 1.0f, 0.0f, 1.2f, 0.0f, 0.35f },     /* RODCHENKO: lines, nodes circling */
                                        { 1.0f, 0.3f, 0.0f, -0.6f, 1.0f, 0.15f },    /* MALEVICH: planes, lying, the other way */
                                        { 0.3f, 1.0f, 0.4f, 1.8f, 0.6f, 0.5f },      /* TATLIN: hatched, slanted, fast */
                                        { 0.7f, 0.7f, 0.2f, -1.0f, 1.0f, 0.25f } };  /* LISSITZKY: a tumbling crystal */

void Construct::draw(DrawCtx &c)
{
    const auto &o = c.o;
    const auto &v = c.v;
    const auto &r = c.r;
    const int style = juce::jlimit(0, NSTY - 1, c.style);
    const auto &per = personas[style];
    const float H = o.H(), E = o.E(), dt = juce::jmin(c.dt, 0.05f), drive = 0.5f * (H + E);
    const bool hit = o.pulse > 0.99f && lastPulse < 0.99f;
    since += dt;

    /* when it changes: hard music on a strong hit after a few seconds, soft music slowly; a change of mood; or
     * time - and FORMS: how often (0: rarely, 1: very often) */
    const float often = std::pow(2.0f, (0.5f - c.forms) * 2.4f);
    const double minGap = juce::jmap(H * 0.6f + E * 0.4f, 5.0f, 2.2f) * often, maxGap = juce::jmap(E, 8.5f, 6.0f) * often;
    const bool moodTurn = std::abs(E - lastE) > 0.22f;
    if ((since > minGap && ((hit && v.onsetStrength > 0.35f) || moodTurn)) || since > maxGap) {
        int nf = form;
        while (nf == form) nf = rnd.nextInt(NFORMS);
        build(nf, juce::jmap(H, 0.7f, 3.5f));
        lastE = E;
    }
    morph = juce::jmin(1.0, morph + dt / juce::jmap(drive, 2.8f, 1.0f));

    /* a hit: a shock wave from a hub */
    if (hit && H > 0.35f) {
        auto &h = nodes[(size_t)hubs[(size_t)rnd.nextInt(3)]];
        shockX = h.px; shockY = h.py; shockZ = h.pz;
        shockT = c.t;
    }
    const float shockAge = (float)(c.t - shockT), shockR = shockAge * (2.2f + 2.0f * H);

    /* the nodes: soft springs to their targets, each circling its own point (as fast as its character and its band
     * want), breathing with its band */
    const float k = 5.0f + 10.0f * drive, damp = 2.6f + 3.0f * drive, sway = o.sway();
    for (int i = 0; i < N; i++) {
        auto &n = nodes[(size_t)i];
        float b = v.bands[(size_t)n.band];
        n.phase += dt * per.spin * (0.8f + b);
        float orb = 0.07f * (1.0f + b);
        float br = 1.0f + (b - 0.35f) * (0.12f + 0.18f * drive);
        float tx = n.tx * br + std::cos(n.phase) * orb, ty = n.ty * br + std::sin(n.phase * 1.3f) * orb, tz = n.tz * br + std::sin(n.phase) * orb;
        tx += std::sin((float)c.t * 0.3f + i * 1.7f) * 0.04f * sway;
        ty += std::sin((float)c.t * 0.23f + i * 2.3f) * 0.04f * sway;
        if (n.band == 5 && n.kind == 's') { tx += jit((int)(c.t * 60) + i * 13) * 0.04f * b * H; ty += jit((int)(c.t * 60) + i * 17) * 0.04f * b * H; }
        if (since < n.delay && morph < 1.0) continue;   /* not yet set off */
        float ax = (tx - n.px) * k - n.vx * damp, ay = (ty - n.py) * k - n.vy * damp, az = (tz - n.pz) * k - n.vz * damp;
        if (shockAge < 1.5f) {
            float dx = n.px - shockX, dy = n.py - shockY, dz = n.pz - shockZ, d = std::sqrt(dx * dx + dy * dy + dz * dz) + 1e-3f;
            if (std::abs(d - shockR) < 0.18f) {
                float s = (1.0f - shockAge / 1.5f) * 7.0f * H;
                ax += dx / d * s; ay += dy / d * s; az += dz / d * s;
            }
        }
        n.vx += ax * dt; n.vy += ay * dt; n.vz += az * dt;
        if (hit) { n.vx += n.px * 1.8f * o.P(); n.vy += n.py * 1.8f * o.P(); n.vz += n.pz * 1.8f * o.P(); }   /* the kick pushes it outwards */
        n.px += n.vx * dt; n.py += n.vy * dt; n.pz += n.vz * dt;
    }

    /* the camera: turning about the character's own axis, gliding to its speed, a soft push on the kick */
    const float sign = per.spin < 0 ? -1.0f : 1.0f;
    const float want = (0.25f + std::abs(per.spin) * 0.12f) * (0.6f + E) * sign * (0.2f + c.camera * 1.6f);
    angVel += (want - angVel) * (1.0f - std::exp(-dt * 1.5f));
    angle += angVel * dt;
    if (hit && c.camera > 0.02f) snap += 0.35f * sign * (0.4f + H);
    lastPulse = o.pulse;
    float stepA = snap * (1.0f - std::exp(-dt * 6.0f));
    angle += stepA;
    snap -= stepA;
    tilt += (per.tilt + std::sin((float)c.t * 0.15f + c.channel) * 0.22f - tilt) * (1.0f - std::exp(-dt * 0.8f));
    float rad = 0.0f;
    for (auto &n : nodes) rad = juce::jmax(rad, std::sqrt(n.px * n.px + n.py * n.py + n.pz * n.pz));
    zoom += (juce::jlimit(0.7f, 1.6f, 1.25f / juce::jmax(rad, 0.4f)) - zoom) * (1.0f - std::exp(-dt * 2.0f));
    const float sc = juce::jmin(r.getWidth(), r.getHeight()) * 0.36f * zoom * (1.0f + 0.05f * o.P());
    const auto ctr = r.getCentre();
    const float al = std::sqrt(per.ax * per.ax + per.ay * per.ay + per.az * per.az), ux = per.ax / al, uy = per.ay / al, uz = per.az / al;
    const float ca = std::cos(angle), sa = std::sin(angle), cb = std::cos(tilt), sb = std::sin(tilt);
    struct P { float x, y, z, f; };
    auto project = [&](float px, float py, float pz) {
        float d = ux * px + uy * py + uz * pz;   /* Rodrigues: about the character's axis */
        float X = ux * d * (1 - ca) + px * ca + (-uz * py + uy * pz) * sa;
        float Y = uy * d * (1 - ca) + py * ca + (uz * px - ux * pz) * sa;
        float Z = uz * d * (1 - ca) + pz * ca + (-uy * px + ux * py) * sa;
        float Y2 = Y * cb - Z * sb, Z2 = Y * sb + Z * cb;
        float f = 2.8f / (3.4f + Z2);
        return P{ ctr.x + X * f * sc, ctr.y + Y2 * f * sc, Z2, f };
    };
    std::vector<P> p((size_t)N);
    for (int i = 0; i < N; i++) p[(size_t)i] = project(nodes[(size_t)i].px, nodes[(size_t)i].py, nodes[(size_t)i].pz);
    auto pt = [&](int i) { return juce::Point<float>(p[(size_t)i].x, p[(size_t)i].y); };
    const float m = (float)morph, me = m * m * (3 - 2 * m);
    const float lw = c.big ? 1.4f : 1.1f;
    auto &g = c.ink;

    /* the planes (MALEVICH, TATLIN, LISSITZKY), back to front */
    if (per.faces > 0.0f) {
        std::vector<std::pair<float, int>> order;
        for (size_t j = 0; j < faces.size(); j++) {
            auto &f = faces[j];
            order.push_back({ (p[(size_t)f[0]].z + p[(size_t)f[1]].z + p[(size_t)f[2]].z) / 3.0f, (int)j });
        }
        std::sort(order.begin(), order.end(), [](auto &a, auto &b) { return a.first > b.first; });
        for (auto &[z, j] : order) {
            auto &f = faces[(size_t)j];
            juce::Path path;
            path.startNewSubPath(pt(f[0]));
            path.lineTo(pt(f[1]));
            path.lineTo(pt(f[2]));
            if (f[3] != f[2]) path.lineTo(pt(f[3]));
            path.closeSubPath();
            float b = v.bands[(size_t)(j % 6)], a = me * per.faces;
            if (style == STY_MALEVICH) {
                g.setColour(j % 4 == 0 ? col::red.withAlpha((0.2f + 0.3f * b) * a) : j % 3 == 0 ? col::navy.withAlpha(0.6f * a) : col::chalk.withAlpha((0.05f + 0.08f * b) * a));
                g.fillPath(path);
            } else if (style == STY_LISSITZKY) {
                g.setColour(col::navy.withAlpha((0.45f + 0.2f * (z + 1.0f) * 0.5f) * a));
                g.fillPath(path);
            } else {
                juce::Graphics::ScopedSaveState ss(g);
                g.reduceClipRegion(path);
                auto bb = path.getBounds();
                g.setColour(col::chalk.withAlpha(0.3f * a * (0.5f + b)));
                for (float h = -bb.getHeight(); h < bb.getWidth(); h += 5.0f)
                    g.drawLine(bb.getX() + h, bb.getY(), bb.getX() + h + bb.getHeight(), bb.getBottom(), 0.6f);
            }
        }
    }
    /* rays: each lit by its band, the bass rays red; they grow out of the hub after a change */
    for (auto &ry : rays) {
        float b = v.bands[(size_t)ry[2]];
        float lit = juce::jlimit(0.0f, 1.0f, (b - 0.22f) * 1.6f);
        if (E > 0.5f) lit = juce::jlimit(0.0f, 1.0f, lit * (0.6f + 0.8f * o.P()));
        lit *= me;
        if (lit < 0.06f) continue;
        bool bass = ry[2] == 0 || ry[2] == 3;
        auto a = pt(ry[0]), bpt = a + (pt(ry[1]) - a) * me;
        g.setColour((bass ? col::red : col::chalk).withAlpha(0.2f + 0.65f * lit));
        g.drawLine({ a, bpt }, lw * (0.7f + 0.5f * lit));
    }
    /* the frame: sharp white lines; the old edges fade, the new ones grow from their middle */
    auto edge = [&](const Edge &e, float amount, bool growing) {
        if (amount < 0.02f) return;
        auto a = pt(e.a), b = pt(e.b);
        if (growing && amount < 1.0f) { auto mid = (a + b) * 0.5f; a = mid + (a - mid) * amount; b = mid + (b - mid) * amount; }
        if (e.primary) {
            g.setColour(col::chalk.withAlpha(0.92f * amount));
            g.drawLine({ a, b }, lw);
        } else
            dashed(g, a, b, col::chalk.withAlpha(0.55f * amount), 0.8f, 2.0f, 4.0f);
    };
    if (me < 1.0f) for (auto &e : edgesOld) edge(e, 1.0f - me, false);
    for (auto &e : edgesNew) edge(e, me, true);
    if (style == STY_MALEVICH || style == STY_LISSITZKY)
        for (auto &f : faces) {
            juce::Path path;
            path.startNewSubPath(pt(f[0])); path.lineTo(pt(f[1])); path.lineTo(pt(f[2]));
            if (f[3] != f[2]) path.lineTo(pt(f[3]));
            path.closeSubPath();
            g.setColour(col::chalk.withAlpha(0.35f * me));
            g.strokePath(path, juce::PathStrokeType(0.7f));
        }

    /* the bubble: a dashed measuring sphere on one node, filled by the bass */
    {
        auto q = p[(size_t)bubble];
        float bR = (14.0f + v.bands[0] * 26.0f) * q.f * (c.big ? 1.0f : 0.7f);
        const float d[] = { 4.0f, 3.0f };
        juce::Path circ, dsh;
        circ.addEllipse(q.x - bR, q.y - bR, bR * 2, bR * 2);
        juce::PathStrokeType(0.9f).createDashedStroke(dsh, circ, d, 2);
        c.top.setColour(col::chalk.withAlpha(0.75f));
        c.top.fillPath(dsh);
        c.top.setColour(col::chalk.withAlpha(0.3f));
        c.top.drawEllipse(q.x - bR, q.y - bR * 0.3f, bR * 2, bR * 0.6f, 0.8f);
        c.top.setColour(col::red.withAlpha(0.9f));
        c.top.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
        c.top.drawText(juce::String(juce::CharPointer_UTF8("Ø ")) + db(v.rmsDb > -99 ? v.rmsDb : -99.0f) + juce::String(juce::CharPointer_UTF8(" дБ")),
                       juce::Rectangle<float>(q.x + bR + 5, q.y - bR * 0.6f - 8, 150, 14), juce::Justification::left);
    }
    /* the nodes: squares (a white frame, a bright core, a red frame when their band is loud) and small dots */
    for (int i = 0; i < N; i++) {
        const auto &n = nodes[(size_t)i];
        auto q = p[(size_t)i];
        float b = v.bands[(size_t)n.band];
        bool hot = b > 0.7f;
        if (n.kind == 'c') {
            float s = 3.4f * q.f * (c.big ? 1.0f : 0.85f);
            c.top.setColour(col::navy.withAlpha(0.95f));
            c.top.fillRect(q.x - s, q.y - s, s * 2, s * 2);
            c.top.setColour(col::chalk.withAlpha(0.95f));
            c.top.drawRect(q.x - s, q.y - s, s * 2, s * 2, 1.0f);
            c.top.fillRect(q.x - s * 0.4f, q.y - s * 0.4f, s * 0.8f, s * 0.8f);
            if (hot) {
                c.top.setColour(col::red.withAlpha(0.9f));
                c.top.drawRect(q.x - s - 3, q.y - s - 3, s * 2 + 6, s * 2 + 6, 1.0f);
            }
        } else {
            float s = 1.8f * q.f * (c.big ? 1.0f : 0.85f);
            c.top.setColour(n.kind == 'k' ? col::navy.withAlpha(0.9f) : (hot ? col::red : col::chalk).withAlpha(0.95f));
            c.top.fillEllipse(q.x - s, q.y - s, s * 2, s * 2);
            c.top.setColour(col::chalk.withAlpha(0.85f));
            c.top.drawEllipse(q.x - s, q.y - s, s * 2, s * 2, 0.8f);
        }
    }
    /* the shock wave: a thin red ring spreading from where it started */
    if (shockAge < 0.6f && H > 0.35f) {
        auto sp = project(shockX, shockY, shockZ);
        c.top.setColour(col::red.withAlpha(0.55f * (1.0f - shockAge / 0.6f) * o.red()));
        float rr = shockR * sc * sp.f * 0.6f;
        c.top.drawEllipse(sp.x - rr, sp.y - rr, rr * 2, rr * 2, 1.0f);
    }
    /* a hub's label on its leader line, the form's name */
    auto &t = c.top;
    auto h = pt(hubs[0]);
    t.setColour(col::chalk.withAlpha(0.55f));
    t.drawLine(h.x + 6, h.y + 6, h.x + 30, h.y + 26, 0.6f);
    t.drawLine(h.x + 30, h.y + 26, h.x + (c.big ? 130.0f : 95.0f), h.y + 26, 0.6f);
    t.setColour(col::chalk.withAlpha(0.85f));
    t.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
    t.drawText(juce::String(juce::CharPointer_UTF8("УЗЕЛ А · ")) + juce::String(juce::roundToInt(v.bands[0] * 100)) + "%",
               juce::Rectangle<float>(h.x + 32, h.y + 11, 160, 14), juce::Justification::left);
    t.setColour(col::red.withAlpha(0.45f + 0.5f * (1.0f - me)));
    t.setFont(Fonts::get().m(c.big ? 14.0f : 10.5f));
    t.drawText(juce::String(juce::CharPointer_UTF8("ФОРМА ")) + juce::String(changes) + ": " + juce::String(juce::CharPointer_UTF8(formCyrillic(form))) + " / " + formName(form),
               juce::Rectangle<float>(r.getX() + 12, r.getBottom() - (c.big ? 28.0f : 20.0f), r.getWidth() - 24, 16), juce::Justification::left);
}

/* ------------------------------------------------------------------------------------ chrome --- */
void drawChrome(DrawCtx &c)
{
    auto &g = c.top;
    const auto &r = c.r;
    g.setFont(Fonts::get().m(c.big ? 14.0f : 11.0f));
    g.setColour(col::chalk.withAlpha(0.78f));
    juce::String name = juce::String(juce::CharPointer_UTF8("КАНАЛ ")) + juce::String(c.channel + 1) + juce::String(juce::CharPointer_UTF8(" · "))
                        + juce::String(juce::CharPointer_UTF8(sourceCyrillic(c.source)));
    g.drawText(name, juce::Rectangle<float>(r.getX() + 12, r.getY() + 8, r.getWidth() - 24, 18), juce::Justification::left);
    g.setColour(col::chalk.withAlpha(0.45f));
    g.setFont(Fonts::get().m(c.big ? 11.0f : 9.5f));
    g.drawText(juce::String(juce::CharPointer_UTF8(styleCyrillic(c.style))) + " / " + styleNames()[c.style],
               juce::Rectangle<float>(r.getX() + 12, r.getY() + (c.big ? 26.0f : 22.0f), r.getWidth() - 24, 14), juce::Justification::left);

    if (c.v.overload > 0.0f)
        stamp(g, juce::String(juce::CharPointer_UTF8("ПЕРЕГРУЗ")), { r.getRight() - (c.big ? 130.0f : 70.0f), r.getY() + (c.big ? 60.0f : 40.0f) }, -0.18f,
              c.big ? 22.0f : 13.0f, col::red, c.v.overload, c.channel * 13);
    if (c.frozen)
        stamp(g, juce::String(juce::CharPointer_UTF8("СТОП-КАДР")), { r.getCentreX(), r.getY() + (c.big ? 54.0f : 36.0f) }, 0.06f,
              c.big ? 18.0f : 11.0f, col::chalk, 0.75f, 5);
    if (c.selected) {   /* the selected channel: red pencil corners */
        auto rr = r.reduced(5.0f);
        g.setColour(col::red.withAlpha(0.9f));
        float l = 16.0f;
        for (auto pnt : { rr.getTopLeft(), rr.getTopRight(), rr.getBottomLeft(), rr.getBottomRight() }) {
            float sx = pnt.x < rr.getCentreX() ? 1.0f : -1.0f, sy = pnt.y < rr.getCentreY() ? 1.0f : -1.0f;
            g.drawLine(pnt.x, pnt.y, pnt.x + l * sx, pnt.y, 1.8f);
            g.drawLine(pnt.x, pnt.y, pnt.x, pnt.y + l * sy, 1.8f);
        }
    }
}
} // namespace v0
