/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include "PluginEditor.h"
#include <cmath>

namespace v0
{
juce::StringArray sourceNames() { return { "MIX", "LOW", "MID", "HIGH", "LEFT", "RIGHT", "SIDE", "AUX 1", "AUX 2", "AUX 3" }; }
juce::StringArray styleNames() { return { "RODCHENKO", "MALEVICH", "TATLIN", "LISSITZKY" }; }
const char *sourceCyrillic(int s)
{
    static const char *n[] = { "СУММА", "НИЗ", "СЕРЕДИНА", "ВЕРХ", "ЛЕВЫЙ", "ПРАВЫЙ", "СТОРОНА", "ВХОД 1", "ВХОД 2", "ВХОД 3" };
    return n[juce::jlimit(0, NSRC - 1, s)];
}
const char *styleCyrillic(int m)
{
    static const char *n[] = { "РОДЧЕНКО", "МАЛЕВИЧ", "ТАТЛИН", "ЛИСИЦКИЙ" };
    return n[juce::jlimit(0, NSTY - 1, m)];
}

void Ring::read(int count, int delay, float *outL, float *outR) const
{
    count = juce::jmin(count, N / 2);
    int end = w.load(std::memory_order_acquire) - delay;
    for (int i = 0; i < count; i++) {
        int j = (end - count + i) & (N - 1);
        outL[i] = l[(size_t)j];
        outR[i] = r[(size_t)j];
    }
}

void Svf::set(float sr, float hz, float q)
{
    g = std::tan(juce::MathConstants<float>::pi * juce::jlimit(10.0f, sr * 0.45f, hz) / sr);
    k = 1.0f / q;
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}
float Svf::lp(float x)
{
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2.0f * v1 - s1;
    s2 = 2.0f * v2 - s2;
    return v2;
}
float Svf::hp(float x)
{
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2.0f * v1 - s1;
    s2 = 2.0f * v2 - s2;
    return x - k * v1 - v2;
}
} // namespace v0

using namespace v0;

/* ------------------------------------------------------------------------------- parameters --- */
static juce::String chId(const char *what, int k) { return juce::String(what) + juce::String(k + 1); }

juce::AudioProcessorValueTreeState::ParameterLayout V0Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto choice = [&](juce::String id, juce::String name, juce::StringArray ch, int def) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{ id, 1 }, name, ch, def));
    };
    auto knob = [&](juce::String id, juce::String name, float lo, float hi, float def, float skewMid, juce::String unit) {
        juce::NormalisableRange<float> r(lo, hi);
        if (skewMid > lo) r.setSkewForCentre(skewMid);
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ id, 1 }, name, r, def,
            juce::AudioParameterFloatAttributes().withLabel(unit).withStringFromValueFunction([unit](float v, int) {
                if (unit == "%") return juce::String(juce::roundToInt(v * 100.0f)) + " %";
                if (unit == "ms") return juce::String(v, v < 10.0f ? 1 : 0) + " ms";
                if (unit == "dB") return (v > 0 ? "+" : "") + juce::String(v, 1) + " dB";
                return juce::String(v, 2);
            })));
    };
    choice("view", "View", { "1", "2", "4" }, 0);
    choice("focus", "Channel", { "1", "2", "3", "4" }, 0);
    const int defSrc[NCH] = { SRC_MIX, SRC_LOW, SRC_MID, SRC_HIGH };
    for (int k = 0; k < NCH; k++) {
        choice(chId("style", k), "Style " + juce::String(k + 1), styleNames(), k);
        choice(chId("src", k), "Source " + juce::String(k + 1), sourceNames(), defSrc[k]);
    }
    knob("level", "Level", -12.0f, 24.0f, 0.0f, 0.0f, "dB");
    knob("forms", "Forms", 0.0f, 1.0f, 0.5f, 0.0f, "%");
    knob("crt", "CRT", 0.0f, 1.0f, 0.5f, 0.0f, "%");
    knob("camera", "Camera", 0.0f, 1.0f, 0.35f, 0.0f, "%");
    knob("organism", "Organism", 0.0f, 1.0f, 0.75f, 0.0f, "%");
    knob("patina", "Patina", 0.0f, 1.0f, 0.5f, 0.0f, "%");
    choice("freeze", "Freeze", { "OFF", "ON" }, 0);
    return layout;
}

juce::StringArray V0Processor::learnable() const
{
    juce::StringArray ids{ "view", "focus" };
    for (int k = 0; k < NCH; k++) { ids.add(chId("style", k)); ids.add(chId("src", k)); }
    ids.addArray({ "level", "camera", "organism", "forms", "crt", "patina", "freeze" });
    return ids;
}

V0Processor::V0Processor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         .withInput("Aux 1", juce::AudioChannelSet::stereo(), false)
                         .withInput("Aux 2", juce::AudioChannelSet::stereo(), false)
                         .withInput("Aux 3", juce::AudioChannelSet::stereo(), false)),
      apvts(*this, nullptr, "V0LN4", createLayout())
{
    for (auto &c : ccMap) c.store(-1);
    for (auto &id : learnable()) learnParams.push_back(param(id));
    for (int k = 0; k < NCH; k++) srcParams[(size_t)k] = param(chId("src", k));
    levelParam = param("level");
    int w, h;
    lastWindow(w, h);
    uiW.store(w);
    uiH.store(h);
    /* the standalone: all four stereo inputs open (the interface's inputs 1-8) */
    if (juce::PluginHostType::getPluginLoadedAs() == wrapperType_Standalone) enableAllBuses();
    setupRemote();
}

/* the phone remote: for a show, the visual's controls in the hand */
void V0Processor::setupRemote()
{
    using K = swtd::remote::Kind;
    remote.addParam("view", "VIEW", "VISUAL", K::choice);
    remote.addParam("freeze", "FREEZE", "VISUAL", K::choice);
    for (auto [id, label] : { std::pair{ "organism", "ORGANISM" }, { "forms", "FORMS" }, { "camera", "CAMERA" },
                              { "crt", "CRT" }, { "patina", "PATINA" }, { "level", "LEVEL" } })
        remote.addParam(id, label, "VISUAL");
    for (int k = 0; k < NCH; k++) {
        remote.addParam(chId("style", k), "STYLE " + juce::String(k + 1), "CHANNELS", K::choice);
        remote.addParam(chId("src", k), "SOURCE " + juce::String(k + 1), "CHANNELS", K::choice);
    }
    remote.start();
}

/* the window's size last used, in Documents/V0LN4/settings.xml: a new instance opens at it */
static juce::File settingsFile()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("V0LN4").getChildFile("settings.xml");
}
void V0Processor::lastWindow(int &w, int &h)
{
    w = 1100; h = 640;
    if (auto xml = juce::XmlDocument::parse(settingsFile())) {
        w = juce::jlimit(480, 8000, xml->getIntAttribute("w", w));
        h = juce::jlimit(300, 5000, xml->getIntAttribute("h", h));
    }
}
void V0Processor::rememberWindow(int w, int h)
{
    juce::XmlElement xml("V0SETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("w", w);
    xml.setAttribute("h", h);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

bool V0Processor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (in != out) return false;
    for (int b = 1; b < layouts.inputBuses.size(); b++) {
        auto s = layouts.inputBuses[b];
        if (!s.isDisabled() && s != juce::AudioChannelSet::stereo() && s != juce::AudioChannelSet::mono()) return false;
    }
    return true;
}

void V0Processor::prepareToPlay(double sampleRate, int)
{
    rate.store(sampleRate);
    float sr = (float)sampleRate;
    for (auto &d : dsp)
        for (int c = 0; c < 2; c++) {
            d.l1[c] = {}; d.l2[c] = {}; d.m1[c] = {}; d.m2[c] = {}; d.h1[c] = {}; d.h2[c] = {};
            d.l1[c].set(sr, 180.0f); d.l2[c].set(sr, 180.0f);
            d.m1[c].set(sr, 250.0f); d.m2[c].set(sr, 2500.0f);
            d.h1[c].set(sr, 3000.0f); d.h2[c].set(sr, 3000.0f);
        }
}

void V0Processor::set(const juce::String &id, float v)
{
    if (auto *p = param(id)) {
        swtd::gestureBegin(p);
        p->setValueNotifyingHost(p->convertTo0to1(v));
        swtd::gestureEnd(p);
    }
}

int V0Processor::ccFor(int index) const
{
    for (int c = 0; c < 128; c++) if (ccMap[(size_t)c].load() == index) return c;
    return -1;
}
void V0Processor::forget(int index)
{
    for (auto &c : ccMap) if (c.load() == index) c.store(-1);
}

void V0Processor::handleMidi(const juce::MidiMessage &m)
{
    if (!m.isController()) return;
    int cc = m.getControllerNumber(), v = m.getControllerValue();
    int l = learning.load();
    if (l >= 0) {
        forget(l);
        ccMap[(size_t)cc].store(l);
        learning.store(-1);
    }
    int idx = ccMap[(size_t)cc].load();
    if (idx < 0 || idx >= (int)learnParams.size()) return;
    if (auto *p = learnParams[(size_t)idx]) {
        float n = (float)v / 127.0f;
        if (std::abs(p->getValue() - n) > 1.0e-4f) p->setValueNotifyingHost(n);
    }
}

void V0Processor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    for (const auto meta : midi) handleMidi(meta.getMessage());

    const int n = buffer.getNumSamples();
    auto mainIn = getBusBuffer(buffer, true, 0);
    const float *ml = mainIn.getNumChannels() > 0 ? mainIn.getReadPointer(0) : nullptr;
    const float *mr = mainIn.getNumChannels() > 1 ? mainIn.getReadPointer(1) : ml;
    const float *al[3] = {}, *ar[3] = {};
    for (int a = 0; a < 3; a++) {
        if (getBusCount(true) > a + 1 && getBus(true, a + 1)->isEnabled()) {
            auto b = getBusBuffer(buffer, true, a + 1);
            if (b.getNumChannels() > 0) { al[a] = b.getReadPointer(0); ar[a] = b.getNumChannels() > 1 ? b.getReadPointer(1) : al[a]; }
        }
    }
    const float gain = juce::Decibels::decibelsToGain(levelParam->convertFrom0to1(levelParam->getValue()));

    for (int k = 0; k < NCH; k++) {
        auto &ring = rings[(size_t)k];
        auto &d = dsp[(size_t)k];
        auto *sp = srcParams[(size_t)k];
        int src = juce::jlimit(0, NSRC - 1, (int)std::lround(sp->convertFrom0to1(sp->getValue())));
        if (src != lastSrc[(size_t)k]) {   /* a new source: its filters start from silence */
            lastSrc[(size_t)k] = src;
            for (int c = 0; c < 2; c++)
                for (auto *f : { &d.l1[c], &d.l2[c], &d.m1[c], &d.m2[c], &d.h1[c], &d.h2[c] }) f->s1 = f->s2 = 0.0f;
        }
        int w = ring.w.load(std::memory_order_relaxed);
        float pk = ring.peak.load(std::memory_order_relaxed);
        for (int i = 0; i < n; i++) {
            float l = 0, r = 0;
            if (src >= SRC_AUX1) {
                int a = src - SRC_AUX1;
                if (al[a]) { l = al[a][i]; r = ar[a][i]; }
            } else if (ml) {
                l = ml[i]; r = mr[i];
                switch (src) {
                    case SRC_LOW: l = d.l2[0].lp(d.l1[0].lp(l)); r = d.l2[1].lp(d.l1[1].lp(r)); break;
                    case SRC_MID: l = d.m2[0].lp(d.m1[0].hp(l)); r = d.m2[1].lp(d.m1[1].hp(r)); break;
                    case SRC_HIGH: l = d.h2[0].hp(d.h1[0].hp(l)); r = d.h2[1].hp(d.h1[1].hp(r)); break;
                    case SRC_LEFT: r = l; break;
                    case SRC_RIGHT: l = r; break;
                    case SRC_SIDE: { float s = 0.5f * (l - r); l = s; r = -s; break; }
                    default: break;
                }
            }
            pk = juce::jmax(pk, std::abs(l), std::abs(r));   /* before LEVEL: the real overload */
            ring.l[(size_t)(w & (Ring::N - 1))] = l * gain;
            ring.r[(size_t)(w & (Ring::N - 1))] = r * gain;
            w++;
        }
        ring.peak.store(pk, std::memory_order_relaxed);
        ring.w.store(w & 0x3fffffff, std::memory_order_release);
    }

    /* the sound passes through (the aux inputs end here); the standalone stays silent */
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);
    if (isStandalone()) buffer.clear();
}

/* ------------------------------------------------------------------------------------ state --- */
void V0Processor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("uiW", uiW.load());
    xml->setAttribute("uiH", uiH.load());
    xml->setAttribute("rail", railShown.load() ? 1 : 0);
    juce::String map;
    for (int c = 0; c < 128; c++) if (ccMap[(size_t)c].load() >= 0) map << c << ":" << ccMap[(size_t)c].load() << " ";
    xml->setAttribute("midi", map.trim());
    copyXmlToBinary(*xml, destData);
}

void V0Processor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    if (xml->hasAttribute("uiW")) {
        uiW.store(juce::jlimit(480, 8000, xml->getIntAttribute("uiW")));
        uiH.store(juce::jlimit(300, 5000, xml->getIntAttribute("uiH")));
    }
    railShown.store(xml->getIntAttribute("rail", 1) != 0);
    for (auto &c : ccMap) c.store(-1);
    for (auto &pair : juce::StringArray::fromTokens(xml->getStringAttribute("midi"), " ", "")) {
        int cc = pair.upToFirstOccurrenceOf(":", false, false).getIntValue();
        int idx = pair.fromFirstOccurrenceOf(":", false, false).getIntValue();
        if (pair.contains(":") && cc >= 0 && cc < 128) ccMap[(size_t)cc].store(idx);
    }
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor *V0Processor::createEditor() { return new V0Editor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new V0Processor(); }
