/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* The modules - what a channel draws on the sheet:
 *   WAVE       the oscilloscope: the wave in chalk (held still by its trigger), its spectrum as hatched bars on a
 *              diagonal, the red wedge and the red pencil at its peak, the peak and the time measured on the drawing
 *   X/Y        the figure: left against right (a goniometer) in a drafted protractor, the correlation measured
 *   CONSTRUCT  a construction in space: a mast, arms, chains and nodes; six bands light its rays, the bass fills its
 *              bubble, a camera goes round it
 * Each draws its moving lines on the ink layer (which keeps an afterglow) and its labels on the top layer, and each
 * moves as the Organism (Analysis.h) feels the music. */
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
    int channel = 0, source = 0, module = 0;
    float timeMs = 20.0f, camera = 0.35f, dt = 1.0f / 60.0f;
    double t = 0.0;
    bool big = true, selected = false, frozen = false;
};

void drawWave(DrawCtx &c);
void drawXY(DrawCtx &c);
void drawChrome(DrawCtx &c);   /* the channel's name, OVERLOAD, FREEZE, the selected channel's corner marks */

class Construct
{
public:
    explicit Construct(int seed);
    void draw(DrawCtx &c);

private:
    struct Node { float x, y, z; char kind; int band; };
    std::vector<Node> nodes;
    std::vector<std::array<int, 3>> edges;   /* a, b, 0 = mast / 1 = dashed */
    std::vector<std::array<int, 3>> rays;    /* hub, target, band */
    std::vector<int> hubs;
    int bubble = 0;
    float angle = 0.0f, tilt = 0.35f, snap = 0.0f, lastPulse = 0.0f;
};
} // namespace v0
