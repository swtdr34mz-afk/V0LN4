/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* What the window knows about the sound (worked out on the window's thread, each frame):
 *   ChannelView - one channel: its latest samples, a 16-bar spectrum, six bands, its level and peak, its onsets
 *   Organism    - the mood of the music, felt over seconds: ENERGY (calm ... driven: how dense the hits come, how
 *                 loud and busy) and HARDNESS (soft ... hard: how sharp the attacks are, how bright the sound), a
 *                 PULSE on every hit and a BREATH that slows down with calm music. Every module draws with it: a
 *                 Juno pad breathes in thick, soft chalk with long afterglow, hard techno cuts in thin, sharp lines,
 *                 jumps on the kick and strobes. It moves slowly, as a living thing calms down or gets excited. */
#pragma once
#include "PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <deque>

namespace v0
{
struct ChannelView
{
    static constexpr int FFT_ORDER = 11, FFT_N = 1 << FFT_ORDER, NBARS = 16, NBANDS = 6;
    std::vector<float> L, R;                  /* the latest samples (newest last) */
    double sr = 48000.0;
    std::array<float, NBARS> bars{};          /* 0..1 */
    std::array<float, NBANDS> bands{};        /* 0..1 */
    float rmsDb = -100.0f, peakDb = -100.0f, level = 0.0f, overload = 0.0f;
    float autoGain = 1.0f;                    /* the drawing's own zoom: quiet sounds drawn as large as loud ones */
    float flux = 0.0f, fluxAvg = 0.0f, onset = 0.0f, onsetStrength = 0.0f, centroid = 0.5f, crest = 0.0f;
    double lastOnset = -10.0, clock = 0.0;
    std::deque<double> onsets;                /* the onsets of the last seconds */

    ChannelView() : fft(FFT_ORDER), window((size_t)FFT_N, juce::dsp::WindowingFunction<float>::hann)
    {
        L.assign(Ring::N / 2, 0.0f);
        R.assign(Ring::N / 2, 0.0f);
        fftBuf.assign(FFT_N * 2, 0.0f);
        prev.assign(FFT_N / 2, 0.0f);
    }

    float onsetRate() const { return (float)onsets.size() / 4.0f; }   /* per second, over the last 4 s */

    void update(Ring &ring, double sampleRate, float dt, bool frozen)
    {
        clock += dt;
        sr = sampleRate;
        overload = juce::jmax(0.0f, overload - dt / 1.6f);
        float pk = ring.peak.exchange(0.0f);
        if (pk >= 0.995f) overload = 1.0f;
        if (frozen) { onset = juce::jmax(0.0f, onset - dt * 3.0f); return; }
        ring.read((int)L.size(), 0, L.data(), R.data());

        /* level, peak, crest (the last 2048 samples) */
        double sum = 0; float p = 0;
        const float *m = L.data() + L.size() - FFT_N, *mr = R.data() + R.size() - FFT_N;
        for (int i = 0; i < FFT_N; i++) {
            float v = 0.5f * (m[i] + mr[i]);
            sum += (double)v * v;
            p = juce::jmax(p, std::abs(v));
            fftBuf[(size_t)i] = v;
        }
        float rms = (float)std::sqrt(sum / FFT_N);
        rmsDb = juce::Decibels::gainToDecibels(rms, -100.0f);
        float pdb = juce::Decibels::gainToDecibels(p, -100.0f);
        peakDb = pdb > peakDb ? pdb : peakDb - dt * 12.0f;
        crest = rms > 1.0e-4f ? juce::jlimit(0.0f, 1.0f, (pdb - rmsDb - 3.0f) / 15.0f) : 0.0f;
        float target = juce::jlimit(1.0f, 10.0f, 0.8f / juce::jmax(p, 0.02f));
        autoGain += (target - autoGain) * (target < autoGain ? 0.35f : 0.015f);
        float lv = juce::jlimit(0.0f, 1.0f, (rmsDb + 48.0f) / 44.0f);
        level += (lv - level) * (lv > level ? 0.5f : 0.08f);

        /* spectrum */
        window.multiplyWithWindowingTable(fftBuf.data(), FFT_N);
        std::fill(fftBuf.begin() + FFT_N, fftBuf.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform(fftBuf.data(), true);
        const int nb = FFT_N / 2;
        const float binHz = (float)(sr / FFT_N);
        double fl = 0, cw = 0, cs = 0;
        for (int b = 1; b < nb; b++) {
            float mag = fftBuf[(size_t)b] / (FFT_N * 0.25f);
            float lg = std::log1p(mag * 200.0f);
            float d = lg - prev[(size_t)b];
            if (d > 0) fl += d;
            prev[(size_t)b] = lg;
            cw += (double)mag * (b * binHz);
            cs += mag;
        }
        auto bandOf = [&](float lo, float hi) {
            int a = juce::jmax(1, (int)(lo / binHz)), z = juce::jlimit(a + 1, nb, (int)(hi / binHz) + 1);
            double e = 0;
            for (int b = a; b < z; b++) { float mag = fftBuf[(size_t)b] / (FFT_N * 0.25f); e += (double)mag * mag; }
            float db = juce::Decibels::gainToDecibels((float)std::sqrt(e), -100.0f);
            return juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 56.0f);
        };
        for (int i = 0; i < NBARS; i++) {
            float lo = 40.0f * std::pow(400.0f, (float)i / NBARS), hi = 40.0f * std::pow(400.0f, (float)(i + 1) / NBARS);
            float v = bandOf(lo, hi);
            bars[(size_t)i] += (v - bars[(size_t)i]) * (v > bars[(size_t)i] ? 0.6f : 0.12f);
        }
        const float edges[NBANDS + 1] = { 20, 90, 280, 900, 2800, 7000, 16000 };
        for (int i = 0; i < NBANDS; i++) {
            float v = bandOf(edges[i], edges[i + 1]);
            bands[(size_t)i] += (v - bands[(size_t)i]) * (v > bands[(size_t)i] ? 0.55f : 0.1f);
        }
        float c = cs > 1.0e-6 ? (float)(cw / cs) : 1000.0f;
        float cn = juce::jlimit(0.0f, 1.0f, std::log2(juce::jmax(c, 200.0f) / 200.0f) / std::log2(40.0f));
        centroid += (cn - centroid) * 0.1f;

        /* onsets: the spectral flux above its own running average */
        flux = (float)fl / nb * 4.0f * (rms > 1.0e-4f ? 1.0f : 0.0f);
        bool hit = flux > fluxAvg * 1.6f + 0.02f && clock - lastOnset > 0.11 && rmsDb > -50.0f;
        fluxAvg += (flux - fluxAvg) * 0.06f;
        if (hit) {
            lastOnset = clock;
            onsets.push_back(clock);
            onset = 1.0f;
            onsetStrength += (juce::jlimit(0.0f, 1.0f, (flux - fluxAvg) * 2.5f) - onsetStrength) * 0.3f;
        } else
            onset = juce::jmax(0.0f, onset - dt * 4.5f);
        while (!onsets.empty() && clock - onsets.front() > 4.0) onsets.pop_front();
        onsetStrength *= std::pow(0.9f, dt);
    }

private:
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    std::vector<float> fftBuf, prev;
};

struct Organism
{
    float energy = 0.3f, hardness = 0.3f;     /* felt: slow (seconds) */
    float pulse = 0.0f;                       /* each hit, quickly fading */
    float breath = 0.0f;                      /* a phase, 0..2pi; slow with calm music */
    float amount = 0.75f;                     /* ORGANISM: 0 = a fixed, neutral drawing */

    void update(const ChannelView &v, float dt)
    {
        float rateN = juce::jlimit(0.0f, 1.0f, v.onsetRate() / 2.4f);
        float loud = juce::jlimit(0.0f, 1.0f, (v.rmsDb + 42.0f) / 32.0f);
        float busy = juce::jlimit(0.0f, 1.0f, v.fluxAvg * 6.0f);
        float e = 0.5f * rateN + 0.3f * loud + 0.2f * busy;
        float h = 0.4f * v.onsetStrength + 0.35f * v.centroid + 0.25f * v.crest;
        h = juce::jlimit(0.0f, 1.0f, (h - 0.12f) * 1.6f);
        if (v.rmsDb < -60.0f) { e = 0.1f; h = hardness; }
        auto follow = [dt](float &x, float to, float up, float down) {
            float tau = to > x ? up : down;
            x += (to - x) * (1.0f - std::exp(-dt / tau));
        };
        follow(energy, e, 1.6f, 4.0f);       /* excited faster than calmed */
        follow(hardness, h, 2.2f, 3.5f);
        pulse = juce::jmax(v.onset, pulse - dt * 3.5f);
        breath = std::fmod(breath + dt * juce::MathConstants<float>::twoPi * (0.08f + 0.5f * E()), juce::MathConstants<float>::twoPi);
    }
    /* what the modules use: the felt mood, as strong as ORGANISM wants it */
    float E() const { return 0.35f + (energy - 0.35f) * amount; }
    float H() const { return 0.35f + (hardness - 0.35f) * amount; }
    float P() const { return pulse * amount; }
    float soft() const { return 1.0f - H(); }

    /* the behaviour it gives */
    float lineWidth() const { return juce::jmap(H(), 1.9f, 0.8f); }
    float spread() const { return juce::jmap(H(), 1.9f, 0.45f); }               /* chalk: blurry ... crisp */
    float trailScale() const { return juce::jmap(H(), 1.35f, 0.45f); }         /* afterglow: long ... short */
    float sway() const { return soft() * (1.0f - E() * 0.6f); }                 /* breathing, drifting */
    bool strobe() const { return H() > 0.55f && E() > 0.5f && pulse > 0.95f && amount > 0.2f; }
    float red() const { return juce::jmap(H(), 0.45f, 1.0f); }

    int state() const { return (E() > 0.5f ? 2 : 0) + (H() > 0.5f ? 1 : 0); }
    const char *stateCyrillic() const { static const char *n[] = { "ПОКОЙ", "НАПРЯЖЕНИЕ", "ПОТОК", "ШТОРМ" }; return n[state()]; }
    const char *stateName() const { static const char *n[] = { "CALM", "TENSION", "FLOW", "STORM" }; return n[state()]; }
};
} // namespace v0
