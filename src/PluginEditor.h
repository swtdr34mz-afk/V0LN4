/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* The window: the sheet (one channel, or four) and, on the right, the controls as the drawing's title block. Each
 * frame: every channel's sound is read and analysed, the Organism feels the music, the ink layer fades (the
 * afterglow) and every channel draws its module.
 *   Mouse: a click on a channel selects it, a double click shows it alone (or all four again), a right click: its
 *          style and source. On a control: drag (Shift: fine), double click: default, wheel; right click: MIDI
 *          learn (the DAW's menu in a DAW, V0LN4's own in the standalone).
 *   Keys:  1-4 a channel, Q one / four, M the next style, S the next source, SPACE freeze, H the controls,
 *          F full screen (the standalone; ESC leaves it). */
#pragma once
#include "PluginProcessor.h"
#include "Modules.h"
#include "SwtdKofi.h"   /* (a copy of swtd-common's) */
#if V0_USE_GL
#include <juce_opengl/juce_opengl.h>
#endif
#include <functional>
#include "SwtdPicture.h"

class V0Editor;

namespace v0ui
{
/* a control bound to a parameter (its ID may follow the selected channel) */
class Ctl : public juce::Component
{
public:
    Ctl(V0Editor &e, std::function<juce::String()> id, juce::String label);
    juce::String id() const { return idFn(); }
    juce::RangedAudioParameter *param() const;
    float value() const;
    void setValue(float v);
    bool menu(const juce::MouseEvent &e);   /* a right click: the host's menu, or MIDI learn */
    bool learning() const;
    void mouseUp(const juce::MouseEvent &e) override;
    juce::String label;

protected:
    V0Editor &ed;
    std::function<juce::String()> idFn;
    bool menuClick = false, inGesture = false;
    void begin();
    void end();
};

class Knob : public Ctl
{
public:
    using Ctl::Ctl;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    int seed = 0;

private:
    float startNorm = 0.0f;
};

/* a field with a value: a click the next, Shift-click the one before */
class Field : public Ctl
{
public:
    using Ctl::Ctl;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
};

/* boxes in a row, one of them chosen (1 / 4; channels 1-4) */
class Segments : public Ctl
{
public:
    using Ctl::Ctl;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
};

/* a push button (an action) or a switch (a parameter) */
class Button : public Ctl
{
public:
    Button(V0Editor &e, std::function<juce::String()> id, juce::String label, std::function<void()> act = nullptr);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    std::function<void()> action;
    std::function<bool()> lit;
};

/* the diagnosis card: the Organism's mood as a point wandering over ENERGY x HARDNESS */
class MoodCard : public juce::Component
{
public:
    explicit MoodCard(V0Editor &e) : ed(e) {}
    void paint(juce::Graphics &) override;
    void push(float e, float h);

private:
    V0Editor &ed;
    std::vector<juce::Point<float>> trace;
};

/* the controls: drawn at 220 x DESIGN_H and scaled to the window's height */
class Rail : public juce::Component
{
public:
    static constexpr int W = 224, DESIGN_H = 760, COLLAPSED = 26;
    explicit Rail(V0Editor &e);
    void paint(juce::Graphics &) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent &) override;
    void refresh();
    int widthFor(int height) const;
    MoodCard mood;

private:
    V0Editor &ed;
    juce::Component content;
    swtd::KofiButton kofi;   /* beside the title, in the free space */
    std::vector<std::unique_ptr<Ctl>> ctls;
    std::vector<float> drawn;
    float scale = 1.0f;
};
} // namespace v0ui

class V0Editor : public juce::AudioProcessorEditor
{
public:
    explicit V0Editor(V0Processor &);
    ~V0Editor() override;

    void paint(juce::Graphics &) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    bool keyPressed(const juce::KeyPress &) override;

    V0Processor &proc;
    v0::Organism organism;
    void frame(double now);                 /* analyse, feel, ask for a repaint (also called by the render tool) */
    void toggleRail();
    void toggleFullScreen();
    void toggleView(int channel = -1);
    void step(const juce::String &id, int by);
    bool isFullScreen() const;
    int focus() const { return proc.choice("focus"); }

private:
    std::array<v0::ChannelView, v0::NCH> views;
    std::array<std::unique_ptr<v0::Construct>, v0::NCH> constructs;
    v0ui::Rail rail;
    juce::Image paper, ink, top, scanlines;
    float layerScale = 1.0f;
    juce::String paperKey;
    std::vector<juce::Rectangle<float>> panels;
    juce::Rectangle<float> visual;
    double clock = 0.0, lastFrame = -1.0;
    float dt = 1.0f / 60.0f;
    float lastPulse = 0.0f, flash = 0.0f;
    void layout();
    void ensureLayers(float physScale);
    int panelAt(juce::Point<float> p) const;
    void channelMenu(int k);
    std::unique_ptr<juce::VBlankAttachment> vblank;
#if V0_USE_GL
    juce::OpenGLContext gl;
#endif
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(V0Editor)
};
