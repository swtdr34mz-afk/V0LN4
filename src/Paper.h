/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* The look: a blueprint (a used one: uneven exposure, grain, folds, a coffee ring, dust, pin holes, faded edges, the
 * lamp's sheen showing only here and there) and the tools drawn on it with: white chalk/ink, the red pencil, stamps. */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace v0
{
namespace col
{
const juce::Colour paper{ 0xff1c477f }, chalk{ 0xffecf2ff }, red{ 0xffe2462f }, navy{ 0xff08142d }, faint{ 0xffb8cbe8 };
}

struct Fonts
{
    juce::Typeface::Ptr mono, sans;
    juce::Font m(float h) const { return juce::Font(juce::FontOptions(mono).withHeight(h)); }
    juce::Font s(float h) const { return juce::Font(juce::FontOptions(sans).withHeight(h)).withExtraKerningFactor(0.12f); }
    static const Fonts &get();
};

/* the sheet: w x h (logical), at scale; grid lines over the panels; stains only inside 'visual' */
juce::Image makePaper(int w, int h, float scale, float patina, juce::Rectangle<float> visual,
                      const std::vector<juce::Rectangle<float>> &panels, juce::uint32 seed);

/* stable jitter (-0.5 .. 0.5), the same for the same index: chalk that does not flicker */
float jit(int i);

using Pts = std::vector<juce::Point<float>>;
/* chalk: a core line, a soft wide dust and a broken grainy pass; spread: 0.4 crisp ... 2 blurry */
void chalk(juce::Graphics &g, const Pts &pts, juce::Colour c, float width, float spread, float alpha, int seed = 0);
void chalkLine(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float width, float spread, float alpha, int seed = 0);
/* the red pencil: a hand-drawn circle (it overshoots where it closes) */
void pencilCircle(juce::Graphics &g, juce::Point<float> c, float r, juce::Colour col, float width, int seed);
void dashed(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float width, float dash = 4.0f, float gap = 4.0f);
/* a rubber stamp: double frame, uneven ink */
void stamp(juce::Graphics &g, const juce::String &text, juce::Point<float> c, float angle, float height, juce::Colour col, float alpha, int seed);
/* a dimension: a bracket with end ticks and its text */
void dimension(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, const juce::String &text, juce::Colour c, float fontH);
} // namespace v0
