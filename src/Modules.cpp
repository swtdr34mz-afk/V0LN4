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
Construct::Construct(int seed)
{
    juce::Random rnd(seed * 977 + 11);
    auto add = [&](float x, float y, float z, char k, int b) { nodes.push_back({ x, y, z, k, b }); return (int)nodes.size() - 1; };
    std::vector<int> mast, arm, chain, sats;
    float lean = (rnd.nextFloat() - 0.5f) * 0.3f;
    for (int i = 0; i < 9; i++) mast.push_back(add(-0.25f + i * (0.07f + lean * 0.1f), -0.9f + i * 0.2f, 0.05f * i - 0.2f, 'k', i % 6));
    for (int i = 0; i < 6; i++) arm.push_back(add(0.15f + i * 0.18f, 0.35f - i * 0.04f + lean, -0.4f + i * 0.12f, 'k', (i + 2) % 6));
    for (int i = 0; i < 7; i++) chain.push_back(add(-1.05f + i * 0.12f, 0.25f + i * 0.09f, 0.5f - i * 0.05f, 's', (i + 1) % 6));
    for (int i = 0; i < 14; i++) {
        float a = rnd.nextFloat() * 2 * PI, rr = 0.7f + rnd.nextFloat() * 0.6f, y = (rnd.nextFloat() - 0.5f) * 1.8f;
        sats.push_back(add(std::cos(a) * rr, y, std::sin(a) * rr, rnd.nextFloat() < 0.4f ? 'c' : 's', i % 6));
    }
    hubs = { add(0.9f, -1.05f, 0.3f, 'c', 0), add(-1.1f, -0.2f, -0.5f, 'c', 3), add(0.2f, 1.05f, 0.6f, 'c', 1) };
    bubble = add(0.55f, 0.75f, 0.35f, 'b', 0);
    for (size_t i = 1; i < mast.size(); i++) edges.push_back({ mast[i - 1], mast[i], 0 });
    for (size_t i = 1; i < arm.size(); i++) edges.push_back({ arm[i - 1], arm[i], 1 });
    edges.push_back({ mast[4], arm[0], 0 });
    for (size_t i = 1; i < chain.size(); i++) edges.push_back({ chain[i - 1], chain[i], 1 });
    edges.push_back({ chain.back(), mast[3], 1 });
    std::vector<int> all = mast;
    all.insert(all.end(), arm.begin(), arm.end());
    all.insert(all.end(), sats.begin(), sats.end());
    for (int k = 0; k < 3; k++)
        for (int i = 0; i < 9; i++) rays.push_back({ hubs[(size_t)k], all[(size_t)((i * 5 + k * 7) % (int)all.size())], (i + k) % 6 });
    angle = rnd.nextFloat() * 2 * PI;
}

void Construct::draw(DrawCtx &c)
{
    const auto &o = c.o;
    const auto &v = c.v;
    const auto &r = c.r;
    const float H = o.H(), E = o.E();

    /* the camera: glides with soft music, jumps on the kick with hard music */
    angle += c.dt * (0.05f + c.camera * 0.7f) * (0.5f + E);
    if (o.pulse > 0.99f && lastPulse < 0.99f && H > 0.5f && c.camera > 0.02f) snap += PI / 7.0f * (0.5f + H);
    lastPulse = o.pulse;
    float step = snap * (1.0f - std::exp(-c.dt * 14.0f));
    angle += step;
    snap -= step;
    tilt = 0.35f + std::sin((float)c.t * 0.11f) * 0.25f + std::sin(o.breath) * 0.08f * o.sway();
    const float zoom = 1.0f + 0.12f * o.P() * H;

    const float drift = 0.07f * o.sway();
    const float sc = juce::jmin(r.getWidth(), r.getHeight()) * 0.36f * zoom;
    const auto ctr = r.getCentre();
    const float ca = std::cos(angle), sa = std::sin(angle), cb = std::cos(tilt), sb = std::sin(tilt);
    struct P { float x, y, f; };
    std::vector<P> p(nodes.size());
    for (size_t i = 0; i < nodes.size(); i++) {
        auto n = nodes[i];
        float ph = (float)i * 1.7f;
        n.x += std::sin((float)c.t * 0.3f + ph) * drift;
        n.y += std::sin((float)c.t * 0.23f + ph * 1.3f) * drift;
        n.z += std::cos((float)c.t * 0.27f + ph) * drift;
        float X = n.x * ca - n.z * sa, Z = n.x * sa + n.z * ca;
        float Y2 = n.y * cb - Z * sb, Z2 = n.y * sb + Z * cb;
        float f = 2.8f / (3.4f + Z2);
        p[i] = { ctr.x + X * f * sc, ctr.y + Y2 * f * sc, f };
    }
    auto pt = [&](int i) { return juce::Point<float>(p[(size_t)i].x, p[(size_t)i].y); };

    /* rays: each lit by its band; the bass rays in red pencil */
    for (auto &ry : rays) {
        float b = v.bands[(size_t)ry[2]];
        float lit = juce::jlimit(0.0f, 1.0f, (b - 0.25f) * 1.6f);
        if (H > 0.55f) lit = juce::jlimit(0.0f, 1.0f, lit * (0.6f + 0.8f * o.P()));   /* hard: they flash */
        if (lit < 0.06f) continue;
        bool bass = ry[2] == 0 || ry[2] == 3;
        auto col = bass ? col::red.withAlpha(o.red()) : col::chalk;
        c.ink.setColour(col.withMultipliedAlpha(0.1f + 0.65f * lit));
        c.ink.drawLine({ pt(ry[0]), pt(ry[1]) }, (0.5f + 1.3f * lit) * (c.big ? 1.0f : 0.8f));
    }
    /* the frame: the mast in chalk over a navy shadow, the rest dashed */
    for (auto &e : edges) {
        if (e[2] == 0) {
            c.ink.setColour(col::navy.withAlpha(0.8f));
            c.ink.drawLine({ pt(e[0]), pt(e[1]) }, (c.big ? 5.0f : 3.5f) * o.lineWidth());
            chalkLine(c.ink, pt(e[0]), pt(e[1]), col::chalk, (c.big ? 1.6f : 1.2f) * o.lineWidth(), o.spread() * 0.6f, 0.9f, e[0]);
        } else
            dashed(c.ink, pt(e[0]), pt(e[1]), col::chalk.withAlpha(0.55f), 1.0f, 2.0f, 3.0f);
    }
    /* the nodes */
    for (size_t i = 0; i < nodes.size(); i++) {
        const auto &n = nodes[i];
        auto q = p[i];
        float lit = v.bands[(size_t)n.band];
        if (n.kind == 'b') {
            float br = (24.0f + v.bands[0] * 30.0f) * q.f * (c.big ? 1.0f : 0.6f);
            const float d[] = { 5.0f, 4.0f };
            juce::Path circ;
            circ.addEllipse(q.x - br, q.y - br, br * 2, br * 2);
            juce::Path dsh;
            juce::PathStrokeType(1.1f).createDashedStroke(dsh, circ, d, 2);
            c.top.setColour(col::chalk.withAlpha(0.8f));
            c.top.fillPath(dsh);
            c.top.setColour(col::chalk.withAlpha(0.3f));
            c.top.drawEllipse(q.x - br, q.y - br * 0.3f, br * 2, br * 0.6f, 0.8f);
            c.top.drawLine(q.x - br - 8, q.y, q.x + br + 8, q.y, 0.6f);
            c.top.drawLine(q.x, q.y - br - 8, q.x, q.y + br + 8, 0.6f);
            c.top.setColour(col::red.withAlpha(0.9f));
            c.top.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
            c.top.drawText(juce::String(juce::CharPointer_UTF8("Ø ")) + db(v.rmsDb > -99 ? v.rmsDb : -99.0f) + juce::String(juce::CharPointer_UTF8(" дБ")),
                           juce::Rectangle<float>(q.x + br + 6, q.y - br * 0.8f - 8, 150, 14), juce::Justification::left);
            continue;
        }
        float s = (n.kind == 'c' ? 4.5f : n.kind == 'k' ? 2.6f : 2.2f) * q.f * (c.big ? 1.0f : 0.75f);
        if (n.kind == 'c') {
            c.ink.setColour(col::navy.withAlpha(0.9f));
            c.ink.fillRect(q.x - s, q.y - s, s * 2, s * 2);
            c.ink.setColour(col::chalk.withAlpha(0.9f));
            c.ink.drawRect(q.x - s, q.y - s, s * 2, s * 2, 1.0f);
            if (lit > 0.5f) {
                c.ink.setColour(col::red.withAlpha(lit));
                c.ink.drawRect(q.x - s - 3, q.y - s - 3, s * 2 + 6, s * 2 + 6, 1.0f);
            }
        } else {
            c.ink.setColour(n.kind == 'k' ? col::chalk.withAlpha(0.95f) : col::navy.withAlpha(0.9f));
            c.ink.fillEllipse(q.x - s, q.y - s, s * 2, s * 2);
            c.ink.setColour(col::chalk.withAlpha(0.8f));
            c.ink.drawEllipse(q.x - s, q.y - s, s * 2, s * 2, 0.8f);
        }
    }
    /* a hub's label on its leader line */
    auto h = pt(hubs[0]);
    auto &g = c.top;
    g.setColour(col::chalk.withAlpha(0.55f));
    g.drawLine(h.x + 8, h.y + 8, h.x + 40, h.y + 34, 0.6f);
    g.drawLine(h.x + 40, h.y + 34, h.x + 120, h.y + 34, 0.6f);
    g.setColour(col::chalk.withAlpha(0.8f));
    g.setFont(Fonts::get().m(c.big ? 13.0f : 10.0f));
    g.drawText(juce::String(juce::CharPointer_UTF8("УЗЕЛ А · ")) + juce::String(juce::roundToInt(v.bands[0] * 100)) + "%",
               juce::Rectangle<float>(h.x + 42, h.y + 18, 140, 14), juce::Justification::left);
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
