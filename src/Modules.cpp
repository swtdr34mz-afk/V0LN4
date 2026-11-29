/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
#include "Modules.h"
#include <cmath>

namespace v0
{
static constexpr float PI = juce::MathConstants<float>::pi;

static juce::String db(float v) { return (v >= 0 ? "+" : juce::String(juce::CharPointer_UTF8("\xe2\x88\x92"))) + juce::String(std::abs(v), 1); }

/* the hatched spectrum on its diagonal (a section in a technical drawing) */
static void spectrum(DrawCtx &c, juce::Point<float> base, float angle, float maxH, float barW)
{
    auto &g = c.top;
    juce::Graphics::ScopedSaveState ss(g);
    g.addTransform(juce::AffineTransform::rotation(angle).translated(base));
    const auto &bars = c.v.bars;
    const float e = 0.6f + 0.6f * c.o.E();
    for (int i = 0; i < ChannelView::NBARS; i++) {
        float h = juce::jmax(2.0f, bars[(size_t)i] * maxH * e), x = (float)i * barW * 1.35f;
        juce::Rectangle<float> b(x, -h, barW, h);
        g.setColour(col::chalk.withAlpha(0.42f));
        g.drawRect(b, 0.8f);
        juce::Graphics::ScopedSaveState s2(g);
        g.reduceClipRegion(b.toNearestInt());
        g.setColour(col::chalk.withAlpha(0.2f + 0.25f * c.o.H()));
        float step = juce::jmap(c.o.H(), 6.0f, 3.0f);
        for (float k = -barW; k < h + barW; k += step) g.drawLine(x, -k, x + barW, -k - barW, 0.7f);
    }
    g.setColour(col::chalk.withAlpha(0.45f));
    g.drawLine(-6.0f, 0.0f, (float)ChannelView::NBARS * barW * 1.35f + 6.0f, 0.0f, 0.8f);
}

void drawWave(DrawCtx &c)
{
    const auto &v = c.v;
    const auto &r = c.r;
    const auto &o = c.o;
    const int size = (int)v.L.size();
    int n = juce::jlimit(64, size / 2, (int)(c.timeMs * 0.001 * v.sr));

    /* the trigger: a rising zero crossing, so the wave stands still */
    int start = size - n;
    {
        const int look = juce::jmin(start - 1, juce::jmax(4096, n * 2));
        float pk = 1.0e-4f;
        for (int i = size - n; i < size; i++) pk = juce::jmax(pk, std::abs(v.L[(size_t)i] + v.R[(size_t)i]));
        bool armed = false;
        for (int i = size - n - look; i <= size - n; i++) {
            float m = v.L[(size_t)i] + v.R[(size_t)i];
            if (m < -0.05f * pk) armed = true;
            else if (armed && m >= 0.0f) { start = i; armed = false; }
        }
    }

    const float sway = o.sway();
    const float mid = r.getCentreY() + std::sin(o.breath) * sway * r.getHeight() * 0.035f;
    const float amp = r.getHeight() * 0.36f * (1.0f + std::sin(o.breath * 0.5f) * 0.05f * sway);
    const float x0 = r.getX() + 8.0f, x1 = r.getRight() - (c.big ? 18.0f : 8.0f);
    const int npts = juce::jlimit(32, 600, (int)((x1 - x0) / (c.big ? 3.0f : 3.5f)));
    std::vector<float> ys((size_t)npts);
    for (int k = 0; k < npts; k++) {
        int a = start + (int)((long long)n * k / npts), b = start + (int)((long long)n * (k + 1) / npts);
        float best = 0.5f * (v.L[(size_t)a] + v.R[(size_t)a]);
        for (int i = a + 1; i < juce::jmax(a + 1, b); i++) {
            float m = 0.5f * (v.L[(size_t)i] + v.R[(size_t)i]);
            if (std::abs(m) > std::abs(best)) best = m;
        }
        ys[(size_t)k] = best;
    }
    /* soft music: the line is smoothed (a brush), hard music: every edge stays */
    int rad = juce::roundToInt(o.soft() * o.soft() * 4.0f);
    if (rad > 0) {
        std::vector<float> sm(ys.size());
        for (int k = 0; k < npts; k++) {
            float s = 0; int cnt = 0;
            for (int j = juce::jmax(0, k - rad); j <= juce::jmin(npts - 1, k + rad); j++) { s += ys[(size_t)j]; cnt++; }
            sm[(size_t)k] = s / (float)cnt;
        }
        ys.swap(sm);
    }
    Pts pts;
    pts.reserve((size_t)npts);
    int top = 0;
    for (int k = 0; k < npts; k++) {
        float x = x0 + (x1 - x0) * (float)k / (float)(npts - 1) + std::sin(o.breath + (float)k * 0.02f) * sway * 3.0f;
        float y = juce::jlimit(r.getY() + 4.0f, r.getBottom() - 4.0f, mid - ys[(size_t)k] * amp * v.autoGain);
        pts.push_back({ x, y });
        if (y < pts[(size_t)top].y) top = k;
    }

    /* the spectrum under it, on the diagonal */
    const float ang = -0.52f;
    const float barW = c.big ? 12.0f : 7.0f;
    spectrum(c, { r.getX() + r.getWidth() * 0.05f, r.getBottom() - (c.big ? 22.0f : 12.0f) }, ang, r.getHeight() * 0.26f, barW);

    /* the wave: a navy shadow line under the chalk (as on the poster), then the chalk */
    const float lw = (c.big ? 2.3f : 1.6f) * o.lineWidth();
    {
        juce::Path shadow;
        for (size_t i = 0; i < pts.size(); i++) i ? shadow.lineTo(pts[i]) : shadow.startNewSubPath(pts[i]);
        c.ink.setColour(col::navy.withAlpha(0.55f));
        c.ink.strokePath(shadow, juce::PathStrokeType(lw * 3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    chalk(c.ink, pts, col::chalk, lw, o.spread() * (c.big ? 1.0f : 0.8f), 0.95f, c.channel);
    /* hard music: an echo shifted by the hit */
    if (o.H() > 0.55f && o.P() > 0.15f) {
        Pts e = pts;
        for (auto &p : e) p += { o.P() * 7.0f, o.P() * 5.0f };
        chalk(c.top, e, col::red, lw * 0.6f, 0.4f, 0.35f * o.P() * o.red(), c.channel + 7);
    }

    /* the measuring: baseline, peak, the red wedge, the pencil circle, the time */
    auto &g = c.top;
    dashed(g, { x0, mid }, { x1, mid }, col::chalk.withAlpha(0.35f), 0.6f, 3.0f, 4.0f);
    auto pk = pts[(size_t)top];
    dashed(g, { pk.x, pk.y + 12.0f }, { pk.x, mid }, col::chalk.withAlpha(0.45f), 0.6f);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::rotation(ang).translated(pk));
        float len = (c.big ? 150.0f : 70.0f) * (0.25f + 0.75f * v.level) * o.red();
        juce::Path wedge;
        wedge.addTriangle(-4.0f, -9.0f, -4.0f, 9.0f, len, 0.0f);
        g.setColour(col::red.withAlpha(0.5f + 0.4f * v.level));
        g.fillPath(wedge);
    }
    pencilCircle(g, pk, c.big ? 11.0f : 7.0f, col::red.withAlpha(0.9f), 1.2f, c.channel * 31 + (int)(c.t * 2.0));
    g.setColour(col::red.withAlpha(0.95f));
    g.setFont(Fonts::get().m(c.big ? 14.0f : 11.0f));
    juce::String pkText = juce::String(juce::CharPointer_UTF8("ПИК ")) + db(v.peakDb > -99 ? v.peakDb : -99.0f) + juce::String(juce::CharPointer_UTF8(" дБ"));
    g.drawText(pkText, juce::Rectangle<float>(pk.x + 16.0f, pk.y - (c.big ? 30.0f : 22.0f), 160, 16), juce::Justification::left);

    float tw = (x1 - x0) * 0.25f;
    juce::String tms = juce::String(c.timeMs * 0.25f, c.timeMs < 40 ? 1 : 0) + juce::String(juce::CharPointer_UTF8(" мс"));
    dimension(g, { x1 - tw, r.getBottom() - 12.0f }, { x1, r.getBottom() - 12.0f }, tms, col::chalk.withAlpha(0.65f), c.big ? 12.0f : 10.0f);
}

void drawXY(DrawCtx &c)
{
    const auto &v = c.v;
    const auto &r = c.r;
    const auto &o = c.o;
    auto &g = c.top;
    const auto ctr = r.getCentre().translated(0, -r.getHeight() * 0.04f);
    const float R = juce::jmin(r.getWidth(), r.getHeight()) * 0.38f;

    /* the protractor */
    dashed(g, { ctr.x - R, ctr.y }, { ctr.x + R, ctr.y }, col::chalk.withAlpha(0.3f), 0.6f);
    dashed(g, { ctr.x, ctr.y - R }, { ctr.x, ctr.y + R }, col::chalk.withAlpha(0.3f), 0.6f);
    g.setColour(col::chalk.withAlpha(0.45f));
    g.drawEllipse(ctr.x - R, ctr.y - R, R * 2, R * 2, 0.9f);
    for (int i = 0; i < 72; i++) {
        float a = (float)i / 72.0f * 2 * PI, l = i % 9 == 0 ? 10.0f : i % 3 == 0 ? 6.0f : 3.0f;
        g.drawLine(ctr.x + std::cos(a) * R, ctr.y + std::sin(a) * R, ctr.x + std::cos(a) * (R + l), ctr.y + std::sin(a) * (R + l), 0.6f);
    }
    for (int s : { -1, 1 }) dashed(g, { ctr.x - R * 0.72f, ctr.y + s * R * 0.72f }, { ctr.x + R * 0.72f, ctr.y - s * R * 0.72f }, col::chalk.withAlpha(0.22f), 0.6f, 2, 5);
    g.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
    g.setColour(col::chalk.withAlpha(0.7f));
    g.drawText(juce::String(juce::CharPointer_UTF8("Л")), juce::Rectangle<float>(ctr.x - R * 0.78f - 16, ctr.y - R * 0.78f - 16, 14, 14), juce::Justification::centred);
    g.drawText(juce::String(juce::CharPointer_UTF8("П")), juce::Rectangle<float>(ctr.x + R * 0.78f + 2, ctr.y - R * 0.78f - 16, 14, 14), juce::Justification::centred);

    /* the figure */
    const int size = (int)v.L.size();
    int n = juce::jlimit(256, size / 2, (int)(juce::jmax(10.0f, c.timeMs) * 0.002 * v.sr));
    int stepN = juce::jmax(1, n / 420);
    Pts pts;
    double sl = 0, sr = 0, slr = 0;
    float sm = 0.4f + 0.55f * o.soft();
    float px = 0, py = 0;
    bool first = true;
    for (int i = size - n; i < size; i += stepN) {
        float l = v.L[(size_t)i], rr = v.R[(size_t)i];
        sl += (double)l * l; sr += (double)rr * rr; slr += (double)l * rr;
        float x = (l - rr) * 0.7071f * v.autoGain, y = -(l + rr) * 0.7071f * v.autoGain;
        float m = std::sqrt(x * x + y * y);
        if (m > 1.0f) { x /= m; y /= m; }
        if (first) { px = x; py = y; first = false; }
        px += (x - px) * (1.0f - sm * 0.6f);
        py += (y - py) * (1.0f - sm * 0.6f);
        pts.push_back({ ctr.x + px * R, ctr.y + py * R });
    }
    chalk(c.ink, pts, col::chalk, (c.big ? 1.3f : 1.0f) * o.lineWidth(), o.spread() * 0.7f, 0.75f, c.channel + 3);

    float corr = (sl > 1e-9 && sr > 1e-9) ? (float)(slr / std::sqrt(sl * sr)) : 0.0f;
    float bx = ctr.x - R, bw = R * 2, by = juce::jmin(r.getBottom() - 16.0f, ctr.y + R + (c.big ? 26.0f : 18.0f));
    g.setColour(col::chalk.withAlpha(0.6f));
    g.drawLine(bx, by, bx + bw, by, 0.8f);
    for (int i = 0; i <= 4; i++) g.drawLine(bx + bw * i / 4.0f, by - 4, bx + bw * i / 4.0f, by + 4, 0.7f);
    float mx = bx + bw * (corr + 1.0f) * 0.5f;
    juce::Path tri;
    tri.addTriangle(mx, by - 2, mx - 6, by - 13, mx + 6, by - 13);
    g.setColour(col::red.withAlpha(0.9f));
    g.fillPath(tri);
    g.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
    g.drawText(juce::String(juce::CharPointer_UTF8("КОРР ")) + (corr >= 0 ? "+" : "-") + juce::String(std::abs(corr), 2),
               juce::Rectangle<float>(mx + 8, by - 26, 140, 14), juce::Justification::left);
}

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
        n.kind = i % 7 == 0 ? 'c' : i % 3 == 0 ? 'k' : 's';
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

void Construct::draw(DrawCtx &c)
{
    const auto &o = c.o;
    const auto &v = c.v;
    const auto &r = c.r;
    const float H = o.H(), E = o.E(), dt = juce::jmin(c.dt, 0.05f);
    const bool hit = o.pulse > 0.99f && lastPulse < 0.99f;
    since += dt;

    /* when it changes: hard music on a strong hit after a few seconds, soft music slowly; a change of mood; or time */
    const double minGap = juce::jmap(H * 0.6f + E * 0.4f, 5.0f, 2.2f), maxGap = juce::jmap(E, 8.5f, 6.0f);
    const bool moodTurn = std::abs(E - lastE) > 0.22f;
    if ((since > minGap && ((hit && v.onsetStrength > 0.35f) || moodTurn)) || since > maxGap) {
        int nf = form;
        while (nf == form) nf = rnd.nextInt(NFORMS);
        build(nf, juce::jmap(H, 0.7f, 3.5f));
        lastE = E;
        swoop = (rnd.nextBool() ? 1.0f : -1.0f) * (0.4f + 0.5f * H);
    }
    const double morphLen = juce::jmap(H, 3.2f, 0.7f);
    morph = juce::jmin(1.0, morph + dt / morphLen);

    /* a hit: a shock wave from a hub (hard music) */
    if (hit && H > 0.35f) {
        auto &h = nodes[(size_t)hubs[(size_t)rnd.nextInt(3)]];
        shockX = h.px; shockY = h.py; shockZ = h.pz;
        shockT = c.t;
    }
    const float shockAge = (float)(c.t - shockT), shockR = shockAge * (2.2f + 2.0f * H);

    /* the nodes: springs to their targets (soft: slow and fluid, hard: tight and snappy), breathing with their band */
    const float k = juce::jmap(H, 5.0f, 26.0f), damp = juce::jmap(H, 3.0f, 7.5f);
    const float sway = o.sway();
    for (int i = 0; i < N; i++) {
        auto &n = nodes[(size_t)i];
        float b = v.bands[(size_t)n.band];
        float started = (float)(since - n.delay);
        float tx = n.tx, ty = n.ty, tz = n.tz;
        float len = std::sqrt(tx * tx + ty * ty + tz * tz) + 1e-3f;
        float breathe = 1.0f + (b - 0.35f) * (0.18f + 0.3f * H) + std::sin((float)c.t * 0.7f + i) * 0.05f * sway;
        tx *= breathe; ty *= breathe; tz *= breathe;
        tx += std::sin((float)c.t * 0.3f + i * 1.7f) * 0.06f * sway;
        ty += std::sin((float)c.t * 0.23f + i * 2.3f) * 0.06f * sway;
        if (n.band == 5 && n.kind == 's') { tx += jit((int)(c.t * 60) + i * 13) * 0.05f * b * H; ty += jit((int)(c.t * 60) + i * 17) * 0.05f * b * H; }
        if (started < 0 && morph < 1.0) continue;   /* not yet set off */
        float ax = (tx - n.px) * k - n.vx * damp, ay = (ty - n.py) * k - n.vy * damp, az = (tz - n.pz) * k - n.vz * damp;
        /* the shock wave passing through */
        if (shockAge < 1.5f) {
            float dx = n.px - shockX, dy = n.py - shockY, dz = n.pz - shockZ, d = std::sqrt(dx * dx + dy * dy + dz * dz) + 1e-3f;
            if (std::abs(d - shockR) < 0.18f) {
                float s = (1.0f - shockAge / 1.5f) * 9.0f * H;
                ax += dx / d * s; ay += dy / d * s; az += dz / d * s;
            }
        }
        n.vx += ax * dt; n.vy += ay * dt; n.vz += az * dt;
        n.px += n.vx * dt; n.py += n.vy * dt; n.pz += n.vz * dt;
        (void)len;
    }

    /* the camera: glides with soft music, jumps on the kick with hard music, swoops at each new form */
    angle += dt * (0.05f + c.camera * 0.6f) * (0.5f + E);
    if (hit && H > 0.5f && c.camera > 0.02f) snap += PI / 7.0f * (0.5f + H) * (rnd.nextBool() ? 1.0f : -1.0f);
    lastPulse = o.pulse;
    float stepA = snap * (1.0f - std::exp(-dt * 14.0f));
    angle += stepA;
    snap -= stepA;
    swoop *= std::exp(-dt * 0.8f);
    tilt = 0.35f + std::sin((float)c.t * 0.11f) * 0.25f + swoop * (float)(1.0 - morph) + std::sin(o.breath) * 0.08f * sway;
    float rad = 0.0f;
    for (auto &n : nodes) rad = juce::jmax(rad, std::sqrt(n.px * n.px + n.py * n.py + n.pz * n.pz));
    zoom += (juce::jlimit(0.7f, 1.6f, 1.25f / juce::jmax(rad, 0.4f)) - zoom) * (1.0f - std::exp(-dt * 2.0f));
    const float sc = juce::jmin(r.getWidth(), r.getHeight()) * 0.36f * zoom * (1.0f + 0.1f * o.P() * H);
    const auto ctr = r.getCentre();
    const float ca = std::cos(angle), sa = std::sin(angle), cb = std::cos(tilt), sb = std::sin(tilt);
    struct P { float x, y, f; };
    std::vector<P> p((size_t)N);
    for (int i = 0; i < N; i++) {
        const auto &n = nodes[(size_t)i];
        float X = n.px * ca - n.pz * sa, Z = n.px * sa + n.pz * ca;
        float Y2 = n.py * cb - Z * sb, Z2 = n.py * sb + Z * cb;
        float f = 2.8f / (3.4f + Z2);
        p[(size_t)i] = { ctr.x + X * f * sc, ctr.y + Y2 * f * sc, f };
    }
    auto pt = [&](int i) { return juce::Point<float>(p[(size_t)i].x, p[(size_t)i].y); };
    const float m = (float)morph, me = m * m * (3 - 2 * m);

    /* rays: each lit by its band, the bass rays in red pencil; they grow out of the hub after a change */
    for (auto &ry : rays) {
        float b = v.bands[(size_t)ry[2]];
        float lit = juce::jlimit(0.0f, 1.0f, (b - 0.25f) * 1.6f);
        if (H > 0.55f) lit = juce::jlimit(0.0f, 1.0f, lit * (0.6f + 0.8f * o.P()));
        lit *= me;
        if (lit < 0.06f) continue;
        bool bass = ry[2] == 0 || ry[2] == 3;
        auto col = bass ? col::red.withAlpha(o.red()) : col::chalk;
        auto a = pt(ry[0]), bpt = a + (pt(ry[1]) - a) * me;
        c.ink.setColour(col.withMultipliedAlpha(0.1f + 0.6f * lit));
        c.ink.drawLine({ a, bpt }, (0.5f + 1.3f * lit) * (c.big ? 1.0f : 0.8f));
    }
    /* the frame: the old edges fade, the new ones grow from both ends */
    auto edge = [&](const Edge &e, float amount, bool growing) {
        if (amount < 0.02f) return;
        auto a = pt(e.a), b = pt(e.b);
        if (growing && amount < 1.0f) { auto mid = (a + b) * 0.5f; a = mid + (a - mid) * amount; b = mid + (b - mid) * amount; }
        if (e.primary) {
            c.ink.setColour(col::navy.withAlpha(0.75f * amount));
            c.ink.drawLine({ a, b }, (c.big ? 4.5f : 3.2f) * o.lineWidth());
            chalkLine(c.ink, a, b, col::chalk, (c.big ? 1.5f : 1.1f) * o.lineWidth(), o.spread() * 0.6f, 0.9f * amount, e.a + e.b * 7);
        } else
            dashed(c.ink, a, b, col::chalk.withAlpha(0.5f * amount), 0.9f, 2.0f, 3.0f);
    };
    if (me < 1.0f) for (auto &e : edgesOld) edge(e, 1.0f - me, false);
    for (auto &e : edgesNew) edge(e, me, true);

    /* the nodes: their size breathes with their band; hot ones go red */
    for (int i = 0; i < N; i++) {
        const auto &n = nodes[(size_t)i];
        auto q = p[(size_t)i];
        float b = v.bands[(size_t)n.band];
        if (i == bubble) {
            float br = (22.0f + v.bands[0] * 34.0f) * q.f * (c.big ? 1.0f : 0.6f);
            const float d[] = { 5.0f, 4.0f };
            juce::Path circ, dsh;
            circ.addEllipse(q.x - br, q.y - br, br * 2, br * 2);
            juce::PathStrokeType(1.1f).createDashedStroke(dsh, circ, d, 2);
            c.top.setColour(col::chalk.withAlpha(0.8f));
            c.top.fillPath(dsh);
            c.top.setColour(col::chalk.withAlpha(0.3f));
            c.top.drawEllipse(q.x - br, q.y - br * 0.3f, br * 2, br * 0.6f, 0.8f);
            c.top.setColour(col::red.withAlpha(0.9f));
            c.top.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
            c.top.drawText(juce::String(juce::CharPointer_UTF8("Ø ")) + db(v.rmsDb > -99 ? v.rmsDb : -99.0f) + juce::String(juce::CharPointer_UTF8(" дБ")),
                           juce::Rectangle<float>(q.x + br + 6, q.y - br * 0.8f - 8, 150, 14), juce::Justification::left);
        }
        float s = (n.kind == 'c' ? 4.2f : n.kind == 'k' ? 2.6f : 2.0f) * q.f * (c.big ? 1.0f : 0.75f) * (0.8f + 0.7f * b);
        bool hot = b > 0.72f;
        if (n.kind == 'c') {
            c.ink.setColour(col::navy.withAlpha(0.9f));
            c.ink.fillRect(q.x - s, q.y - s, s * 2, s * 2);
            c.ink.setColour((hot ? col::red : col::chalk).withAlpha(0.9f));
            c.ink.drawRect(q.x - s, q.y - s, s * 2, s * 2, 1.0f);
        } else {
            c.ink.setColour(n.kind == 'k' ? (hot ? col::red : col::chalk).withAlpha(0.95f) : col::navy.withAlpha(0.9f));
            c.ink.fillEllipse(q.x - s, q.y - s, s * 2, s * 2);
            c.ink.setColour((hot ? col::red : col::chalk).withAlpha(0.8f));
            c.ink.drawEllipse(q.x - s, q.y - s, s * 2, s * 2, 0.8f);
        }
    }
    /* the shock wave, drawn: a red pencil ring spreading from where it started */
    if (shockAge < 0.6f && H > 0.35f) {
        float X = shockX * ca - shockZ * sa, Z = shockX * sa + shockZ * ca, Y2 = shockY * cb - Z * sb, Z2 = shockY * sb + Z * cb, f = 2.8f / (3.4f + Z2);
        juce::Point<float> sp(ctr.x + X * f * sc, ctr.y + Y2 * f * sc);
        c.top.setColour(col::red.withAlpha(0.6f * (1.0f - shockAge / 0.6f) * o.red()));
        float rr = shockR * sc * f * 0.6f;
        c.top.drawEllipse(sp.x - rr, sp.y - rr, rr * 2, rr * 2, 1.2f);
    }
    /* the form's name and a hub's label, pencilled in */
    auto &g = c.top;
    auto h = pt(hubs[0]);
    g.setColour(col::chalk.withAlpha(0.55f));
    g.drawLine(h.x + 8, h.y + 8, h.x + 40, h.y + 34, 0.6f);
    g.drawLine(h.x + 40, h.y + 34, h.x + 120, h.y + 34, 0.6f);
    g.setColour(col::chalk.withAlpha(0.8f));
    g.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
    g.drawText(juce::String(juce::CharPointer_UTF8("УЗЕЛ ")) + juce::String(changes) + juce::String(juce::CharPointer_UTF8(" · ")) + juce::String(juce::roundToInt(v.bands[0] * 100)) + "%",
               juce::Rectangle<float>(h.x + 42, h.y + 18, 160, 14), juce::Justification::left);
    float na = 0.45f + 0.5f * (1.0f - me);
    g.setColour(col::red.withAlpha(na));
    g.setFont(Fonts::get().m(c.big ? 14.0f : 10.5f));
    g.drawText(juce::String(juce::CharPointer_UTF8("ФОРМА ")) + juce::String(changes) + ": " + juce::String(juce::CharPointer_UTF8(formCyrillic(form))) + " / " + formName(form),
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
    g.drawText(juce::String(juce::CharPointer_UTF8(moduleCyrillic(c.module))) + " / " + moduleNames()[c.module],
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
