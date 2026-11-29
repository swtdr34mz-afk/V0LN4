/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* Two kinds of music to play into V0LN4 without a DAW: hard techno (a kick at 132 BPM, hats, a clap, an acid line)
 * and a soft pad (a Juno-like chord: detuned saws, a slow filter, chorus, no drums). */
#pragma once
#include <cmath>
#include <cstdint>

struct Signals
{
    double sr = 48000.0, t = 0.0;
    uint32_t rnd = 12345;
    float lpL = 0, lpR = 0, hpN = 0, prevN = 0, acidLp = 0, acidBp = 0, padL1 = 0, padL2 = 0, padR1 = 0, padR2 = 0;
    double ph[12] = {};

    float noise() { rnd = rnd * 1664525u + 1013904223u; return (float)(rnd >> 8) / 8388608.0f - 1.0f; }

    /* one sample of techno; mix 0 = techno, 1 = pad (a crossfade between them) */
    void next(float mix, float &l, float &r)
    {
        const double TAU = 6.283185307179586;
        const double beat = 60.0 / 132.0, six = beat / 4.0;
        double tb = std::fmod(t, beat), ts = std::fmod(t, six);
        int step = (int)(t / six) % 16;
        float tech = 0, techR = 0;
        /* kick */
        float kf = 45.0f + 110.0f * std::exp(-(float)tb * 30.0f);
        ph[0] += TAU * kf / sr;
        float kick = std::sin((float)ph[0]) * std::exp(-(float)tb * 7.0f) * 0.9f;
        kick = std::tanh(kick * 1.8f);
        /* hats: every 16th, open on the off-beat */
        float n = noise();
        hpN = n - prevN + 0.6f * hpN; prevN = n;
        float hatDecay = (step % 4 == 2) ? 18.0f : 70.0f;
        float hat = hpN * std::exp(-(float)ts * hatDecay) * 0.22f;
        /* clap on 2 and 4 */
        int bt = (int)(t / beat) % 4;
        float clap = (bt == 1 || bt == 3) ? n * std::exp(-(float)tb * 22.0f) * 0.35f : 0.0f;
        /* acid line */
        static const int notes[16] = { 0, 0, 12, 0, 3, 0, 15, 0, 0, 7, 0, 10, 0, 12, 3, 0 };
        float f = 55.0f * std::pow(2.0f, notes[step] / 12.0f);
        ph[1] += f / sr;
        float saw = (float)(2.0 * (ph[1] - std::floor(ph[1])) - 1.0);
        float cut = 300.0f + 2600.0f * std::exp(-(float)ts * 18.0f) * (0.6f + 0.4f * std::sin((float)t * 0.7f));
        float g = std::tan(3.14159f * cut / (float)sr), k = 0.25f;
        float hp = (saw - (k + g) * acidBp - acidLp) / (1 + g * (k + g));
        float bp = g * hp + acidBp; acidBp = g * hp + bp;
        float lp = g * bp + acidLp; acidLp = g * bp + lp;
        float acid = std::tanh(lp * 1.6f) * 0.3f * std::exp(-(float)ts * 4.0f);
        tech = kick + clap + acid + hat * 0.7f;
        techR = kick + clap + acid + hat * 1.2f;

        /* the pad: a chord of detuned saws, a slow low-pass, chorus (the right side a little detuned) */
        static const float chordA[4] = { 48, 55, 59, 64 }, chordB[4] = { 45, 52, 57, 60 };
        bool second = std::fmod(t, 8.0) > 4.0;
        float padL = 0, padR = 0;
        for (int v = 0; v < 4; v++) {
            float note = second ? chordB[v] : chordA[v];
            float hz = 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f);
            ph[2 + v] += hz * (1.0 + 0.003 * std::sin(t * 0.6 + v)) / sr;
            ph[6 + v] += hz * (1.004 + 0.003 * std::sin(t * 0.47 + v)) / sr;
            padL += (float)(2.0 * (ph[2 + v] - std::floor(ph[2 + v])) - 1.0);
            padR += (float)(2.0 * (ph[6 + v] - std::floor(ph[6 + v])) - 1.0);
        }
        float pc = 700.0f + 500.0f * std::sin((float)t * 0.35f);
        float a = 1.0f - std::exp(-6.2832f * pc / (float)sr);
        padL1 += (padL - padL1) * a; padL2 += (padL1 - padL2) * a;
        padR1 += (padR - padR1) * a; padR2 += (padR1 - padR2) * a;
        float swell = 0.12f * (0.8f + 0.2f * std::sin((float)t * 0.5f));

        l = tech * 0.55f * (1.0f - mix) + padL2 * swell * mix;
        r = techR * 0.55f * (1.0f - mix) + padR2 * swell * mix;
        t += 1.0 / sr;
    }
};
