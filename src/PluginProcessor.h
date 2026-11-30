/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* V0LN4 as a plugin (VST3, AU on the Mac, LV2 and VST3 on Linux) and a standalone app: one, two or four living
 * constructions, each with a character of its own, moved by the sound. The sound passes through
 * untouched (the standalone stays silent: no feedback through the speakers); four channels are taken from it - the
 * mix, its lows, mids and highs, left, right, the side, or one of three extra stereo inputs (the sidechains in a DAW,
 * the interface's inputs 3-8 in the standalone) - and written into ring buffers the window draws from. */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "SwtdRemote.h"
#include <array>
#include <atomic>

namespace v0
{
constexpr int NCH = 4;
enum Source { SRC_MIX, SRC_LOW, SRC_MID, SRC_HIGH, SRC_LEFT, SRC_RIGHT, SRC_SIDE, SRC_AUX1, SRC_AUX2, SRC_AUX3, NSRC };
enum Style { STY_RODCHENKO, STY_MALEVICH, STY_TATLIN, STY_LISSITZKY, NSTY };
juce::StringArray sourceNames();
juce::StringArray styleNames();
const char *sourceCyrillic(int s);   /* the source's name on the drawing (СУММА, НИЗ ...) */
const char *styleCyrillic(int m);

/* one channel's sound for the window: left and right, written by the audio thread, read by the window (the window
 * reads well behind the writer; a torn read only ever shows as one frame's glitch in a picture) */
struct Ring
{
    static constexpr int N = 1 << 15;
    std::array<float, N> l{}, r{};
    std::atomic<int> w{0};
    std::atomic<float> peak{0.0f};   /* the highest |sample| since the window last looked */
    void read(int count, int delay, float *outL, float *outR) const;
};

/* a state-variable filter (TPT): the band splits */
struct Svf
{
    float g = 0, k = 1.41421356f, a1 = 0, a2 = 0, a3 = 0, s1 = 0, s2 = 0;
    void set(float sr, float hz, float q = 0.70710678f);
    float lp(float x);
    float hp(float x);
};
} // namespace v0

class V0Processor : public juce::AudioProcessor
{
public:
    V0Processor();
    ~V0Processor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "V0LN4"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "V0LN4"; }
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(const juce::String &id) const { return apvts.getParameter(id); }
    float value(const juce::String &id) const { auto *p = param(id); return p->convertFrom0to1(p->getValue()); }
    int choice(const juce::String &id) const { return (int)std::lround(value(id)); }
    void set(const juce::String &id, float v);   /* from the window: a gesture, the host told */

    std::array<v0::Ring, v0::NCH> rings;
    std::atomic<double> rate{48000.0};
    bool isStandalone() const { return wrapperType == wrapperType_Standalone; }

    /* MIDI learn of its own (the standalone; in a DAW, the DAW's menu does it): a CC moves the parameter it learnt */
    std::atomic<int> learning{-1};                    /* a parameter's index waiting for a CC (-1: none) */
    std::array<std::atomic<int>, 128> ccMap;          /* CC -> the parameter's index (-1: none) */
    juce::StringArray learnable() const;              /* the parameters in learn order (their IDs) */
    int ccFor(int index) const;
    void forget(int index);

    /* the window: its size and whether the controls show, kept with the project; a new instance opens as the last */
    std::atomic<int> uiW{1100}, uiH{640};
    std::atomic<bool> railShown{true};
    static void lastWindow(int &w, int &h);
    static void rememberWindow(int w, int h);

    /* the phone remote (swtd-remote/): the view, freeze, the knobs and the four channels from a phone on the Wi-Fi */
    swtd::remote::Remote remote{"V0LN4", juce::Colour(0xffe2462f), this};

private:
    void setupRemote();
    struct ChannelDsp { v0::Svf l1[2], l2[2], m1[2], m2[2], h1[2], h2[2]; };
    std::array<ChannelDsp, v0::NCH> dsp;
    std::array<int, v0::NCH> lastSrc{};
    /* looked up once (no strings, no allocations on the audio thread) */
    std::vector<juce::RangedAudioParameter *> learnParams;
    std::array<juce::RangedAudioParameter *, v0::NCH> srcParams{};
    juce::RangedAudioParameter *levelParam = nullptr;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi(const juce::MidiMessage &m);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(V0Processor)
};
