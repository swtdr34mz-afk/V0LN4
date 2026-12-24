/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include <cmath>
#include "SwtdPicture.h"

using namespace v0;
static constexpr float PI = juce::MathConstants<float>::pi;
static juce::String U(const char *s) { return juce::String(juce::CharPointer_UTF8(s)); }
static juce::String chId(const char *what, int k) { return juce::String(what) + juce::String(k + 1); }

namespace v0ui
{
/* ------------------------------------------------------------------------------------ control --- */
Ctl::Ctl(V0Editor &e, std::function<juce::String()> id, juce::String l) : label(std::move(l)), ed(e), idFn(std::move(id)) {}
juce::RangedAudioParameter *Ctl::param() const { return ed.proc.param(id()); }
float Ctl::value() const { auto *p = param(); return p ? p->convertFrom0to1(p->getValue()) : 0.0f; }
void Ctl::setValue(float v)
{
    if (auto *p = param()) p->setValueNotifyingHost(p->convertTo0to1(v));
}
void Ctl::begin() { if (auto *p = param()) { swtd::gestureBegin(p); inGesture = true; } }
void Ctl::end() { if (inGesture) if (auto *p = param()) swtd::gestureEnd(p); inGesture = false; }
bool Ctl::learning() const { return ed.proc.learning.load() >= 0 && ed.proc.learning.load() == ed.proc.learnable().indexOf(id()); }
void Ctl::mouseUp(const juce::MouseEvent &) { menuClick = false; }

bool Ctl::menu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick || id().isEmpty()) return menuClick;
    if (auto *host = ed.getHostContext())
        if (auto m = host->getContextMenuForParameter(param())) {
            m->showNativeMenu(ed.getMouseXYRelative());
            return true;
        }
    auto &proc = ed.proc;
    int idx = proc.learnable().indexOf(id());
    int cc = proc.ccFor(idx);
    juce::PopupMenu m;
    m.addSectionHeader(param() ? param()->getName(40) : label);
    m.addItem(1, proc.learning.load() == idx ? "MIDI Learn: move a controller ..." : "MIDI Learn", true, proc.learning.load() == idx);
    if (cc >= 0) m.addItem(2, "Forget MIDI (CC " + juce::String(cc) + ")");
    if (proc.learning.load() >= 0) m.addItem(3, "Cancel MIDI Learn");
    juce::Component::SafePointer<Ctl> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [self, idx](int r) {
        if (!self) return;
        auto &p = self->ed.proc;
        if (r == 1) p.learning.store(idx);
        if (r == 2) p.forget(idx);
        if (r == 3) p.learning.store(-1);
        self->repaint();
    });
    return true;
}

static void caption(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &t, bool learn)
{
    g.setFont(Fonts::get().s(10.5f));
    g.setColour(learn ? col::red : col::chalk.withAlpha(0.72f));
    g.drawText(learn ? "MIDI ?" : t, r, juce::Justification::centred);
}

/* --------------------------------------------------------------------------------------- knob --- */
void Knob::paint(juce::Graphics &g)
{
    auto *p = param();
    if (!p) return;
    const float w = (float)getWidth(), d = 40.0f, R = d * 0.5f, cx = w * 0.5f, cy = R + 6.0f;
    const float norm = p->getValue();
    const float wob = jit(seed) * 0.05f;
    const float a0 = -0.75f * PI + wob, a1 = 0.75f * PI + wob;
    /* the scale, drafted */
    for (int i = 0; i <= 10; i++) {
        float a = a0 + (a1 - a0) * (float)i / 10.0f - PI * 0.5f;
        float l = (i == 0 || i == 5 || i == 10) ? 6.0f : 3.5f;
        g.setColour(col::chalk.withAlpha(0.55f));
        g.drawLine(cx + std::cos(a) * (R + 3), cy + std::sin(a) * (R + 3), cx + std::cos(a) * (R + 3 + l), cy + std::sin(a) * (R + 3 + l), 0.7f);
    }
    /* the knob: a navy body, its edge in chalk, the lamp's light on one part of the rim only */
    g.setColour(col::navy.withAlpha(0.72f));
    g.fillEllipse(cx - R, cy - R, d, d);
    g.setColour(col::chalk.withAlpha(0.75f));
    g.drawEllipse(cx - R, cy - R, d, d, 1.0f);
    juce::Path sheen;
    sheen.addCentredArc(cx, cy, R - 2.5f, R - 2.5f, 0.0f, -1.6f + jit(seed + 3) * 0.3f, -0.5f + jit(seed + 4) * 0.3f, true);
    g.setColour(juce::Colour(0xfffff3dc).withAlpha(0.22f + 0.1f * (jit(seed + 5) + 0.5f)));
    g.strokePath(sheen, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(col::chalk.withAlpha(0.18f));
    g.drawEllipse(cx - R * 0.55f, cy - R * 0.55f, R * 1.1f, R * 1.1f, 0.6f);
    /* the pointer: red pencil */
    float a = a0 + (a1 - a0) * norm - PI * 0.5f;
    g.setColour(col::red);
    g.drawLine(cx + std::cos(a) * R * 0.2f, cy + std::sin(a) * R * 0.2f, cx + std::cos(a) * (R - 2), cy + std::sin(a) * (R - 2), 2.0f);
    g.fillEllipse(cx + std::cos(a) * (R - 4) - 2.2f, cy + std::sin(a) * (R - 4) - 2.2f, 4.4f, 4.4f);
    caption(g, { 0, d + 14.0f, w, 14 }, label, learning());
    g.setFont(Fonts::get().m(10.5f));
    g.setColour(col::chalk.withAlpha(0.5f));
    g.drawText(p->getCurrentValueAsText(), juce::Rectangle<float>(0, d + 27.0f, w, 12), juce::Justification::centred);
}
void Knob::mouseDown(const juce::MouseEvent &e)
{
    if (menu(e)) return;
    begin();
    startNorm = param()->getValue();
}
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick) return;
    float sens = e.mods.isShiftDown() ? 1000.0f : 200.0f;
    float n = juce::jlimit(0.0f, 1.0f, startNorm - (float)e.getDistanceFromDragStartY() / sens);
    param()->setValueNotifyingHost(n);
}
void Knob::mouseUp(const juce::MouseEvent &e) { Ctl::mouseUp(e); end(); }
void Knob::mouseDoubleClick(const juce::MouseEvent &)
{
    begin();
    param()->setValueNotifyingHost(param()->getDefaultValue());
    end();
}
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    begin();
    param()->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, param()->getValue() + w.deltaY * 0.08f));
    end();
}

/* -------------------------------------------------------------------------------------- field --- */
static int choices(juce::RangedAudioParameter *p)
{
    if (auto *c = dynamic_cast<juce::AudioParameterChoice *>(p)) return c->choices.size();
    return 2;
}
void Field::paint(juce::Graphics &g)
{
    auto *p = param();
    if (!p) return;
    auto r = getLocalBounds().toFloat();
    caption(g, r.removeFromTop(14).withTrimmedLeft(2), label, learning());
    r = r.reduced(1.0f, 2.0f);
    g.setColour(col::navy.withAlpha(0.6f));
    g.fillRect(r);
    g.setColour(col::chalk.withAlpha(0.7f));
    g.drawRect(r, 0.9f);
    g.setFont(Fonts::get().m(14.0f));
    g.setColour(col::chalk);
    g.drawText(p->getCurrentValueAsText(), r, juce::Justification::centred);
    g.setColour(col::red.withAlpha(0.85f));
    g.drawText(U("\xe2\x80\xb9"), r.removeFromLeft(18), juce::Justification::centred);
    g.drawText(U("\xe2\x80\xba"), r.removeFromRight(18), juce::Justification::centred);
}
void Field::mouseDown(const juce::MouseEvent &e)
{
    if (menu(e)) return;
    int n = choices(param());
    int v = (juce::roundToInt(value()) + (e.mods.isShiftDown() || e.x < 22 ? n - 1 : 1)) % n;
    begin();
    setValue((float)v);
    end();
}

/* ----------------------------------------------------------------------------------- segments --- */
void Segments::paint(juce::Graphics &g)
{
    auto *p = param();
    if (!p) return;
    auto r = getLocalBounds().toFloat();
    caption(g, r.removeFromTop(14), label, learning());
    r = r.reduced(1.0f, 2.0f);
    int n = choices(p), cur = juce::roundToInt(value());
    float w = r.getWidth() / (float)n;
    auto *c = dynamic_cast<juce::AudioParameterChoice *>(p);
    for (int i = 0; i < n; i++) {
        juce::Rectangle<float> b(r.getX() + w * (float)i + 1.5f, r.getY(), w - 3.0f, r.getHeight());
        if (i == cur) {
            g.setColour(col::chalk.withAlpha(0.88f));
            g.fillRect(b);
            g.setColour(col::navy);
        } else {
            g.setColour(col::chalk.withAlpha(0.55f));
            g.drawRect(b, 0.8f);
            g.setColour(col::chalk.withAlpha(0.8f));
        }
        g.setFont(Fonts::get().m(15.0f));
        g.drawText(c ? c->choices[i] : juce::String(i), b, juce::Justification::centred);
    }
}
void Segments::mouseDown(const juce::MouseEvent &e)
{
    if (menu(e)) return;
    int n = choices(param());
    auto r = getLocalBounds().toFloat().withTrimmedTop(14);
    int i = juce::jlimit(0, n - 1, (int)(((float)e.x - r.getX()) / r.getWidth() * (float)n));
    begin();
    setValue((float)i);
    end();
}

/* ------------------------------------------------------------------------------------- button --- */
Button::Button(V0Editor &e, std::function<juce::String()> id, juce::String l, std::function<void()> act) : Ctl(e, std::move(id), std::move(l)), action(std::move(act)) {}
void Button::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat().reduced(1.5f);
    bool on = lit ? lit() : (param() && value() > 0.5f);
    g.setColour(on ? col::red.withAlpha(0.85f) : col::navy.withAlpha(0.6f));
    g.fillRect(r);
    g.setColour(on ? col::red : col::chalk.withAlpha(0.65f));
    g.drawRect(r, 0.9f);
    g.setFont(Fonts::get().s(10.5f));
    g.setColour(learning() ? col::red : col::chalk.withAlpha(on ? 1.0f : 0.8f));
    g.drawText(learning() ? "MIDI ?" : label, r, juce::Justification::centred);
}
void Button::mouseDown(const juce::MouseEvent &e)
{
    if (action) {
        if (!e.mods.isPopupMenu()) action();
        return;
    }
    if (menu(e)) return;
    begin();
    setValue(value() > 0.5f ? 0.0f : 1.0f);
    end();
}

/* ---------------------------------------------------------------------------------- mood card --- */
void MoodCard::push(float e, float h)
{
    trace.push_back({ e, h });
    if (trace.size() > 150) trace.erase(trace.begin());
}
void MoodCard::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    caption(g, r.removeFromTop(14), U("ДИАГНОЗ · ORGANISM"), false);
    auto st = r.removeFromBottom(18);
    auto plot = r.reduced(16.0f, 4.0f).withTrimmedBottom(10.0f);
    plot = plot.withSizeKeepingCentre(juce::jmin(plot.getWidth(), plot.getHeight()), juce::jmin(plot.getWidth(), plot.getHeight()));
    g.setColour(col::navy.withAlpha(0.5f));
    g.fillRect(plot);
    g.setColour(col::chalk.withAlpha(0.6f));
    g.drawRect(plot, 0.9f);
    dashed(g, { plot.getCentreX(), plot.getY() }, { plot.getCentreX(), plot.getBottom() }, col::chalk.withAlpha(0.3f), 0.6f, 2, 3);
    dashed(g, { plot.getX(), plot.getCentreY() }, { plot.getRight(), plot.getCentreY() }, col::chalk.withAlpha(0.3f), 0.6f, 2, 3);
    g.setFont(Fonts::get().m(9.5f));
    g.setColour(col::chalk.withAlpha(0.38f));
    auto q = plot.reduced(4.0f);
    g.drawText(U("ПОКОЙ"), q, juce::Justification::bottomLeft);
    g.drawText(U("НАПРЯЖ."), q, juce::Justification::topLeft);
    g.drawText(U("ПОТОК"), q, juce::Justification::bottomRight);
    g.drawText(U("ШТОРМ"), q, juce::Justification::topRight);
    g.setFont(Fonts::get().s(9.0f));
    g.setColour(col::chalk.withAlpha(0.55f));
    g.drawText(U("ENERGY \xe2\x86\x92"), juce::Rectangle<float>(plot.getX(), plot.getBottom() + 1, plot.getWidth(), 11), juce::Justification::centred);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::rotation(-PI * 0.5f, plot.getX() - 7, plot.getCentreY()));
        g.drawText(U("HARDNESS \xe2\x86\x92"), juce::Rectangle<float>(plot.getX() - 7 - plot.getHeight() * 0.5f, plot.getCentreY() - 6, plot.getHeight(), 11), juce::Justification::centred);
    }
    auto at = [&](juce::Point<float> v) { return juce::Point<float>(plot.getX() + v.x * plot.getWidth(), plot.getBottom() - v.y * plot.getHeight()); };
    for (size_t i = 1; i < trace.size(); i++) {
        g.setColour(col::chalk.withAlpha(0.08f + 0.5f * (float)i / (float)trace.size()));
        g.drawLine({ at(trace[i - 1]), at(trace[i]) }, 1.0f);
    }
    auto &o = ed.organism;
    auto now = at({ o.E(), o.H() });
    pencilCircle(g, now, 6.0f + 4.0f * o.pulse, col::red, 1.2f, 7);
    g.setColour(col::red);
    g.fillEllipse(now.x - 2.5f, now.y - 2.5f, 5, 5);
    g.setFont(Fonts::get().m(12.5f));
    g.drawText(juce::String(o.stateName()) + U(" \xc2\xb7 ") + U(o.stateCyrillic()), st, juce::Justification::centred);
}

/* --------------------------------------------------------------------------------------- rail --- */
Rail::Rail(V0Editor &e) : mood(e), ed(e)
{
    addAndMakeVisible(content);
    content.setInterceptsMouseClicks(false, true);
    kofi.setBounds(170, 20, 24, 24);
    content.addAndMakeVisible(kofi);
    auto fixed = [](const char *id) { return [s = juce::String(id)] { return s; }; };
    auto ch = [&e](const char *what) { return [&e, w = juce::String(what)] { return w + juce::String(e.focus() + 1); }; };
    ctls.push_back(std::make_unique<Segments>(e, fixed("view"), "VIEW"));
    ctls.push_back(std::make_unique<Segments>(e, fixed("focus"), "CHANNEL"));
    ctls.push_back(std::make_unique<Field>(e, ch("style"), "STYLE"));
    ctls.push_back(std::make_unique<Field>(e, ch("src"), "SOURCE"));
    const char *knobs[6][2] = { { "level", "LEVEL" }, { "camera", "CAMERA" }, { "organism", "ORGANISM" }, { "forms", "FORMS" }, { "crt", "CRT" }, { "patina", "PATINA" } };
    for (int i = 0; i < 6; i++) {
        auto k = std::make_unique<Knob>(e, fixed(knobs[i][0]), knobs[i][1]);
        k->seed = i * 37 + 5;
        ctls.push_back(std::move(k));
    }
    ctls.push_back(std::make_unique<Button>(e, fixed("freeze"), "FREEZE"));
    auto hide = std::make_unique<Button>(e, fixed(""), "HIDE", [&e] { e.toggleRail(); });
    ctls.push_back(std::move(hide));
    /* PHONE: the phone remote's QR code (lit while the remote is on) */
    auto phone = std::make_unique<Button>(e, fixed(""), "PHONE", nullptr);
    phone->action = [&e, b = phone.get()] { e.proc.remote.showPanel(*b); };
    phone->lit = [&e] { return e.proc.remote.isEnabled(); };
    ctls.push_back(std::move(phone));
    if (e.proc.isStandalone()) {
        auto full = std::make_unique<Button>(e, fixed(""), "FULL", [&e] { e.toggleFullScreen(); });
        full->lit = [&e] { return e.isFullScreen(); };
        ctls.push_back(std::move(full));
    }
    for (auto &c : ctls) content.addAndMakeVisible(*c);
    content.addAndMakeVisible(mood);
    drawn.assign(ctls.size(), -1.0f);

    const int x = 14, w = W - 28;
    ctls[0]->setBounds(x, 100, 88, 44);
    ctls[1]->setBounds(x + 96, 100, w - 96, 44);
    ctls[2]->setBounds(x, 152, w, 44);
    ctls[3]->setBounds(x, 200, w, 44);
    for (int i = 0; i < 6; i++) ctls[(size_t)(4 + i)]->setBounds(x + (i % 3) * (w / 3), 254 + (i / 3) * 86, w / 3, 84);
    mood.setBounds(x, 432, w, 200);
    int nb = (int)ctls.size() - 10;
    for (int i = 0; i < nb; i++) ctls[(size_t)(10 + i)]->setBounds(x + i * (w / nb), 642, w / nb, 30);
}

int Rail::widthFor(int height) const
{
    if (!ed.proc.railShown.load()) return COLLAPSED;
    return juce::roundToInt((float)W * juce::jlimit(0.55f, 1.35f, (float)height / (float)DESIGN_H));
}

void Rail::resized()
{
    bool shown = ed.proc.railShown.load();
    content.setVisible(shown);
    scale = (float)getWidth() / (float)W;
    content.setBounds(0, 0, W, DESIGN_H);
    content.setTransform(juce::AffineTransform::scale(scale));
}

void Rail::mouseDown(const juce::MouseEvent &)
{
    if (!ed.proc.railShown.load()) ed.toggleRail();
}

void Rail::refresh()
{
    for (size_t i = 0; i < ctls.size(); i++) {
        auto &c = *ctls[i];
        float v = c.param() ? c.param()->getValue() + (float)c.id().hashCode() * 1.0e-9f + (c.learning() ? 7.0f : 0.0f) : 0.0f;
        if (auto *b = dynamic_cast<Button *>(&c); b != nullptr && b->lit)   /* (FULL, PHONE: lit from elsewhere) */
            v = b->lit() ? 1.0f : 0.0f;
        if (v != drawn[i]) { drawn[i] = v; c.repaint(); }
    }
    mood.push(ed.organism.E(), ed.organism.H());
    if (isShowing() && content.isVisible()) mood.repaint();
}

void Rail::paint(juce::Graphics &g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour(col::navy.withAlpha(0.84f));
    g.fillRect(b);
    g.setColour(col::chalk.withAlpha(0.55f));
    g.drawLine(b.getX() + 1.5f, 0, b.getX() + 1.5f, b.getBottom(), 1.0f);
    g.setColour(col::chalk.withAlpha(0.25f));
    g.drawLine(b.getX() + 4.5f, 0, b.getX() + 4.5f, b.getBottom(), 0.6f);

    if (!ed.proc.railShown.load()) {
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::rotation(-PI * 0.5f).translated(b.getRight() - 7.0f, b.getBottom() - 14.0f));
        g.setFont(Fonts::get().m(16.0f));
        g.setColour(col::chalk.withAlpha(0.85f));
        g.drawText(U("V0LN4  \xc2\xb7  H"), juce::Rectangle<float>(0, -16, 200, 16), juce::Justification::left);
        return;
    }
    g.addTransform(juce::AffineTransform::scale(scale));
    /* the header */
    g.setFont(Fonts::get().m(42.0f));   /* (the mono face: its zero is a zero) */
    g.setColour(col::chalk.withAlpha(0.95f));
    g.drawText("V0LN4", juce::Rectangle<float>(13, 10, 200, 44), juce::Justification::left);
    g.setFont(Fonts::get().m(11.5f));
    g.setColour(col::red.withAlpha(0.95f));
    g.drawText(U("ВОЛНА \xc2\xb7 С1-41 \xc2\xb7 ОСЦИЛЛОГРАФ"), juce::Rectangle<float>(15, 54, 200, 14), juce::Justification::left);
    g.setColour(col::chalk.withAlpha(0.6f));
    g.drawText("SWTD.AUDIO", juce::Rectangle<float>(15, 70, 200, 14), juce::Justification::left);
    g.setColour(col::chalk.withAlpha(0.35f));
    g.drawLine(14, 90, (float)W - 14, 90, 0.7f);
    /* the title block */
    juce::Rectangle<float> tb(14, 684, (float)W - 28, 60);
    g.setColour(col::chalk.withAlpha(0.6f));
    g.drawRect(tb, 0.9f);
    g.drawLine(tb.getX(), tb.getY() + 20, tb.getRight(), tb.getY() + 20, 0.6f);
    g.drawLine(tb.getX(), tb.getY() + 40, tb.getRight(), tb.getY() + 40, 0.6f);
    g.drawLine(tb.getX() + 120, tb.getY(), tb.getX() + 120, tb.getY() + 20, 0.6f);
    g.setFont(Fonts::get().m(10.5f));
    g.setColour(col::chalk.withAlpha(0.7f));
    g.drawText(U("ЧЕРТЁЖ № 41"), tb.withHeight(20).withTrimmedLeft(5), juce::Justification::centredLeft);
    g.drawText("v" + juce::String(JucePlugin_VersionString), tb.withHeight(20).withTrimmedLeft(125), juce::Justification::centredLeft);
    g.drawText(U("ЛИСТ 1 \xc2\xb7 swtdr34mz"), tb.withY(tb.getY() + 20).withHeight(20).withTrimmedLeft(5), juce::Justification::centredLeft);
    g.setColour(col::chalk.withAlpha(0.45f));
    g.drawText("RIGHT CLICK: MIDI LEARN", tb.withY(tb.getY() + 40).withHeight(20).withTrimmedLeft(5), juce::Justification::centredLeft);
}
} // namespace v0ui

/* ===================================================================================== editor === */
V0Editor::V0Editor(V0Processor &p) : AudioProcessorEditor(p), proc(p), rail(*this)
{
    for (int k = 0; k < NCH; k++) constructs[(size_t)k] = std::make_unique<Construct>(k + 1);
    addAndMakeVisible(rail);
    const int w = proc.uiW.load(), h = proc.uiH.load();   /* (the limits below resize it once already) */
    setResizable(true, true);
    setResizeLimits(480, 300, 8000, 5000);
    setSize(w, h);
    setWantsKeyboardFocus(true);
    vblank = std::make_unique<juce::VBlankAttachment>(this, [this] { frame(juce::Time::getMillisecondCounterHiRes() * 0.001); });
#if V0_USE_GL
    gl.setComponentPaintingEnabled(true);
    gl.setContinuousRepainting(false);
    gl.attachTo(*this);
#endif
}

V0Editor::~V0Editor()
{
#if V0_USE_GL
    gl.detach();
#endif
    V0Processor::rememberWindow(getWidth(), getHeight());
}

void V0Editor::resized()
{
    proc.uiW.store(getWidth());
    proc.uiH.store(getHeight());
    int rw = rail.widthFor(getHeight());
    rail.setBounds(getWidth() - rw, 0, rw, getHeight());
    layout();
}

void V0Editor::layout()
{
    visual = getLocalBounds().toFloat().withTrimmedRight((float)rail.getWidth());
    panels.clear();
    auto area = visual.reduced(10.0f);
    const int view = proc.choice("view");
    if (view == 0)
        panels.push_back(area);
    else if (view == 1) {
        const float gap = 8.0f, w = (area.getWidth() - gap) * 0.5f;
        panels.push_back(area.withWidth(w));
        panels.push_back(area.withTrimmedLeft(w + gap));
    } else {
        const float gap = 8.0f, w = (area.getWidth() - gap) * 0.5f, h = (area.getHeight() - gap) * 0.5f;
        for (int k = 0; k < NCH; k++)
            panels.push_back({ area.getX() + (float)(k % 2) * (w + gap), area.getY() + (float)(k / 2) * (h + gap), w, h });
    }
}

void V0Editor::ensureLayers(float phys)
{
    const int w = juce::jmax(1, getWidth()), h = juce::jmax(1, getHeight());
    float s = juce::jmin(phys, std::sqrt(2.6e6f / (float)(w * h)));
    int iw = juce::roundToInt((float)w * s), ih = juce::roundToInt((float)h * s);
    if (!ink.isValid() || ink.getWidth() != iw || ink.getHeight() != ih) {
        layerScale = s;
        ink = swtd::picture(juce::Image::ARGB, iw, ih, true);
        top = swtd::picture(juce::Image::ARGB, iw, ih, true);
        scanlines = swtd::picture(juce::Image::ARGB, w, h, true);
        juce::Graphics sg(scanlines);
        sg.setColour(juce::Colours::black.withAlpha(0.2f));
        for (int y = 0; y < h; y += 3) sg.fillRect(0, y, w, 1);
        juce::ColourGradient vg(juce::Colours::transparentBlack, (float)w * 0.5f, (float)h * 0.5f, juce::Colour(0x80000410), 0, 0, true);
        sg.setGradientFill(vg);
        sg.fillAll();
    }
    float patina = std::round(proc.value("patina") * 10.0f) / 10.0f;
    juce::String key = juce::String(w) + "x" + juce::String(h) + "/" + juce::String(patina) + "/" + juce::String(proc.choice("view")) + "/"
                       + juce::String(rail.getWidth()) + "/" + juce::String(phys);
    if (key != paperKey) {
        paperKey = key;
        std::vector<juce::Rectangle<float>> grid(panels);
        paper = makePaper(w, h, juce::jmin(phys, 2.0f), patina, visual, grid, 41);
    }
}

int V0Editor::panelAt(juce::Point<float> p) const
{
    if (panels.size() == 1) return focus();
    for (size_t k = 0; k < panels.size(); k++) if (panels[k].expanded(4.0f).contains(p)) return (int)k;
    return -1;
}

void V0Editor::frame(double now)
{
    dt = lastFrame < 0 ? 1.0f / 60.0f : (float)juce::jlimit(1.0 / 240.0, 0.1, now - lastFrame);
    lastFrame = now;
    clock += dt;
    bool frozen = proc.choice("freeze") != 0;
    for (int k = 0; k < NCH; k++) views[(size_t)k].update(proc.rings[(size_t)k], proc.rate.load(), dt, frozen);
    int moodCh = 0;
    for (int k = 0; k < NCH; k++) if (proc.choice(chId("src", k)) == SRC_MIX) { moodCh = k; break; }
    organism.amount = proc.value("organism");
    if (!frozen) organism.update(views[(size_t)moodCh], dt);
    if (organism.strobe() && organism.pulse > 0.99f && lastPulse <= 0.99f) flash = 1.0f;
    lastPulse = organism.pulse;
    const int want = proc.choice("view") == 0 ? 1 : proc.choice("view") == 1 ? 2 : NCH;
    if ((int)panels.size() != want || rail.widthFor(getHeight()) != rail.getWidth()) resized();
    rail.refresh();
    repaint();
}

void V0Editor::paint(juce::Graphics &g)
{
    const float phys = (float)g.getInternalContext().getPhysicalPixelScaleFactor();
    if (panels.empty()) layout();
    ensureLayers(phys);
    const auto bounds = getLocalBounds().toFloat();
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    g.drawImage(paper, bounds);

    const bool frozen = proc.choice("freeze") != 0;
    const bool single = panels.size() == 1;
    if (!frozen) {
        ink.clear(ink.getBounds());   /* sharp, frame by frame: no afterglow, no blur */
        top.clear(top.getBounds());
        juce::Graphics gi(ink), gt(top);
        gi.addTransform(juce::AffineTransform::scale(layerScale));
        gt.addTransform(juce::AffineTransform::scale(layerScale));
        for (size_t i = 0; i < panels.size(); i++) {
            int k = single ? focus() : (int)i;
            juce::Graphics::ScopedSaveState s1(gi), s2(gt);
            gi.reduceClipRegion(panels[i].toNearestInt());
            gt.reduceClipRegion(panels[i].toNearestInt());
            DrawCtx c{ gi, gt, panels[i].reduced(4.0f), views[(size_t)k], organism };
            c.channel = k;
            c.source = proc.choice(chId("src", k));
            c.style = proc.choice(chId("style", k));
            c.forms = proc.value("forms");
            c.camera = proc.value("camera");
            c.dt = dt;
            c.t = clock;
            c.big = panels.size() <= 2;
            c.selected = !single && k == focus();
            constructs[(size_t)k]->draw(c);
            drawChrome(c);
        }
    }
    g.drawImage(ink, bounds);
    g.drawImage(top, bounds);
    /* CRT: a faint second image a pixel over (the tube's convergence), scanlines, the tube's dark corners */
    if (const float crt = proc.value("crt"); crt > 0.01f) {
        g.setOpacity(0.14f * crt);
        g.drawImage(ink, bounds.translated(1.0f, 0.0f));
        g.drawImage(top, bounds.translated(1.0f, 0.0f));
        g.setOpacity(crt);
        g.drawImage(scanlines, bounds);
        g.setOpacity(1.0f);
    }

    /* the frames: each channel's border, the sheet's double border */
    g.setColour(col::chalk.withAlpha(0.5f));
    for (auto &p : panels) g.drawRect(p, 0.8f);
    g.setColour(col::chalk.withAlpha(0.3f));
    g.drawRect(visual.reduced(4.0f), 0.7f);
    if (frozen)
        for (size_t i = 0; i < panels.size(); i++)
            stamp(g, U("СТОП-КАДР"), { panels[i].getCentreX(), panels[i].getY() + (single ? 58.0f : 40.0f) }, 0.06f, single ? 18.0f : 11.0f, col::chalk, 0.8f, 5);
    if (single) {   /* the Organism's diagnosis, pencilled in */
        g.setFont(Fonts::get().m(13.0f));
        g.setColour(col::red.withAlpha(0.6f + 0.35f * organism.pulse));
        g.drawText(U("РЕЖИМ: ") + U(organism.stateCyrillic()), panels[0].withTrimmedRight(14.0f).withTrimmedTop(10.0f).withHeight(18.0f), juce::Justification::right);
    }
    if (flash > 0.0f) {   /* a hard hit, strobed */
        g.setColour(col::chalk.withAlpha(0.08f * flash));
        g.fillRect(visual);
        flash = juce::jmax(0.0f, flash - dt * 6.0f);
        if (flash >= 0.999f) flash = 0.99f;
    }
}

/* ------------------------------------------------------------------------------------- input --- */
void V0Editor::step(const juce::String &id, int by)
{
    if (auto *c = dynamic_cast<juce::AudioParameterChoice *>(proc.param(id))) {
        int n = c->choices.size();
        proc.set(id, (float)((c->getIndex() + by + n) % n));
    }
}

void V0Editor::toggleView(int channel)
{
    if (proc.choice("view") != 0) {
        if (channel >= 0) proc.set("focus", (float)channel);
        proc.set("view", 0.0f);
    } else
        proc.set("view", 2.0f);
}

void V0Editor::toggleRail()
{
    proc.railShown.store(!proc.railShown.load());
    resized();
    rail.resized();
    repaint();
}

bool V0Editor::isFullScreen() const
{
    return juce::Desktop::getInstance().getKioskModeComponent() == getTopLevelComponent();
}

void V0Editor::toggleFullScreen()
{
    if (!proc.isStandalone()) return;
    auto &d = juce::Desktop::getInstance();
    if (isFullScreen()) d.setKioskModeComponent(nullptr);
    else if (auto *topLevel = getTopLevelComponent()) d.setKioskModeComponent(topLevel, false);
}

void V0Editor::channelMenu(int k)
{
    if (k < 0) return;
    juce::PopupMenu m, mods, srcs;
    m.addSectionHeader("CHANNEL " + juce::String(k + 1));
    for (int i = 0; i < NSTY; i++) m.addItem(100 + i, styleNames()[i], true, proc.choice(chId("style", k)) == i);
    for (int i = 0; i < NSRC; i++) srcs.addItem(200 + i, sourceNames()[i], true, proc.choice(chId("src", k)) == i);
    m.addSubMenu("Source", srcs);
    m.addSeparator();
    m.addItem(1, proc.choice("view") == 0 ? "Show all four (Q)" : "Show this one (Q)");
    m.addItem(2, proc.railShown.load() ? "Hide the controls (H)" : "Show the controls (H)");
    if (proc.isStandalone()) m.addItem(3, "Full screen (F)", true, isFullScreen());
    juce::Component::SafePointer<V0Editor> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ juce::Desktop::getMousePosition(), juce::Desktop::getMousePosition() }),
                    [self, k](int r) {
                        if (!self) return;
                        if (r >= 100 && r < 100 + NSTY) self->proc.set(chId("style", k), (float)(r - 100));
                        if (r >= 200 && r < 200 + NSRC) self->proc.set(chId("src", k), (float)(r - 200));
                        if (r == 1) self->toggleView(k);
                        if (r == 2) self->toggleRail();
                        if (r == 3) self->toggleFullScreen();
                    });
}

void V0Editor::mouseDown(const juce::MouseEvent &e)
{
    int k = panelAt(e.position);
    if (e.mods.isPopupMenu()) { channelMenu(k); return; }
    if (k >= 0 && panels.size() > 1) proc.set("focus", (float)k);
    grabKeyboardFocus();
}

void V0Editor::mouseDoubleClick(const juce::MouseEvent &e)
{
    int k = panelAt(e.position);
    if (k >= 0) toggleView(k);
}

bool V0Editor::keyPressed(const juce::KeyPress &key)
{
    auto c = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());
    if (c >= '1' && c <= '4') { proc.set("focus", (float)(c - '1')); return true; }
    if (c == 'q') { toggleView(focus()); return true; }
    if (c == 'm') { step(chId("style", focus()), 1); return true; }
    if (c == 's') { step(chId("src", focus()), 1); return true; }
    if (c == ' ') { proc.set("freeze", proc.choice("freeze") ? 0.0f : 1.0f); return true; }
    if (c == 'h') { toggleRail(); return true; }
    if (c == 'f') { toggleFullScreen(); return true; }
    if (key == juce::KeyPress::escapeKey && isFullScreen()) { toggleFullScreen(); return true; }
    return false;
}
