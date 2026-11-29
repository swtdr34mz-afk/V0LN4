/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* What a channel draws on the sheet: a living construction in space, drawn sharp like a 1980s vector animation (thin
 * white lines, red rays, square nodes; no blur, no afterglow).
 *
 * It takes one form after another (a Tatlin tower, a sphere, a lattice, gyroscope rings, a rolling surface, a burst,
 * a chain, a mast) - each time with a variation of its own - and travels between them node by node, with momentum.
 * Every node circles its own point and breathes with its band, the kick sends shock waves through it, the hats make
 * the small nodes tremble. The music decides when it changes (and FORMS how often).
 *
 * Each channel has a character (STYLE) of its own, so four constructions never move alike:
 *   RODCHENKO   lines and rays only, nodes circling fast, turning about the upright axis
 *   MALEVICH    planes appear between the nodes (red, navy, almost clear), slow, lying, turning the other way
 *   TATLIN      hatched planes like a technical drawing, nodes spinning fast, a slanted axis
 *   LISSITZKY   dark solid facets with white edges, a tumbling crystal                                              */
#pragma once
#include "Analysis.h"
#include "Paper.h"

namespace v0
{
struct DrawCtx
{
    juce::Graphics &ink, &top;
    juce::Rectangle<float> r;
    const ChannelView &v;
    const Organism &o;
    int channel = 0, source = 0, style = 0;
    float forms = 0.5f, camera = 0.35f, dt = 1.0f / 60.0f;
    double t = 0.0;
    bool big = true, selected = false, frozen = false;
};

void drawChrome(DrawCtx &c);   /* the channel's name, OVERLOAD, FREEZE, the selected channel's corner marks */

class Construct
{
public:
    explicit Construct(int seed);
    void draw(DrawCtx &c);

    static constexpr int N = 48, NFORMS = 8;
    static const char *formName(int f);
    static const char *formCyrillic(int f);

private:
    struct Node { float px, py, pz, vx, vy, vz, tx, ty, tz, delay, phase; int band; char kind; };
    struct Edge { int a, b; bool primary; };
    std::vector<Node> nodes;
    std::vector<Edge> edgesOld, edgesNew;
    std::vector<std::array<int, 4>> faces;   /* quads (a triangle repeats its last corner) */
    std::vector<std::array<int, 3>> rays;    /* hub, target, band */
    std::vector<int> hubs;
    int bubble = 0, form = 0, changes = 0;
    juce::Random rnd;
    double since = 0.0, morph = 1.0, shockT = -10.0;
    float shockX = 0, shockY = 0, shockZ = 0;
    float angle = 0.0f, angVel = 0.0f, tilt = 0.35f, snap = 0.0f, lastPulse = 0.0f, zoom = 1.0f, lastE = 0.3f;
    void build(int f, float speed);
};
} // namespace v0
