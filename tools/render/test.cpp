/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* V0LN4's checks: the window's size kept, MIDI learn (and kept with the project), the sound passing through untouched,
 * the inputs, the organism telling techno from a pad.   v0_test                                                  */
#include "PluginEditor.h"
#include "signals.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::MemoryBlock state;
    {   /* the window's size */
        V0Processor proc;
        { V0Editor ed(proc); ed.setSize(1000, 600); }
        { V0Editor ed(proc); check(ed.getWidth() == 1000 && ed.getHeight() == 600, "opened again: the size it was left at"); }
        { V0Editor ed(proc); ed.setSize(800, 450); }
        proc.getStateInformation(state);
    }
    {
        V0Processor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        V0Editor ed(proc);
        check(ed.getWidth() == 800 && ed.getHeight() == 450, "a project loaded: its size");
        ed.setSize(1200, 700);
    }
    {
        V0Processor proc;
        V0Editor ed(proc);
        check(ed.getWidth() == 1200 && ed.getHeight() == 700, "a new instance: the size last used");
    }
    {   /* MIDI learn */
        V0Processor proc;
        proc.prepareToPlay(48000, 256);
        juce::AudioBuffer<float> buf(2, 256);
        buf.clear();
        juce::MidiBuffer midi;
        int idx = proc.learnable().indexOf("camera");
        proc.learning.store(idx);
        midi.addEvent(juce::MidiMessage::controllerEvent(1, 21, 127), 0);
        proc.processBlock(buf, midi);
        check(proc.ccFor(idx) == 21 && proc.learning.load() == -1, "MIDI learn: CC 21 learnt for CAMERA");
        check(std::abs(proc.value("camera") - 1.0f) < 1e-3f, "CC 21 at 127: CAMERA at its top");
        midi.clear();
        midi.addEvent(juce::MidiMessage::controllerEvent(1, 21, 0), 0);
        proc.processBlock(buf, midi);
        check(proc.value("camera") < 1e-3f, "CC 21 at 0: CAMERA at its bottom");
        midi.clear();
        int vi = proc.learnable().indexOf("view");
        proc.learning.store(vi);
        midi.addEvent(juce::MidiMessage::controllerEvent(1, 74, 127), 0);
        proc.processBlock(buf, midi);
        check(proc.choice("view") == 2, "a CC on a switch: VIEW to four channels");
        juce::MemoryBlock st;
        proc.getStateInformation(st);
        V0Processor p2;
        p2.setStateInformation(st.getData(), (int)st.getSize());
        check(p2.ccFor(idx) == 21 && p2.ccFor(vi) == 74, "the learnt CCs kept with the project");
    }
    {   /* the sound passes through untouched */
        V0Processor proc;
        proc.prepareToPlay(48000, 512);
        juce::AudioBuffer<float> buf(2, 512);
        Signals s;
        for (int i = 0; i < 512; i++) { float l, r; s.next(0.0f, l, r); buf.setSample(0, i, l); buf.setSample(1, i, r); }
        juce::AudioBuffer<float> copy(buf);
        juce::MidiBuffer midi;
        proc.processBlock(buf, midi);
        bool same = true;
        for (int c = 0; c < 2; c++) for (int i = 0; i < 512; i++) same &= buf.getSample(c, i) == copy.getSample(c, i);
        check(same, "the sound passes through untouched");
        check(proc.rings[0].w.load() == 512, "every channel's ring written");
    }
    {   /* the inputs: main stereo (= out), up to three aux; mono too */
        V0Processor proc;
        auto layout = proc.getBusesLayout();
        layout.inputBuses.getReference(1) = juce::AudioChannelSet::stereo();
        check(proc.checkBusesLayoutSupported(layout), "an aux input (a sidechain) accepted");
        layout.inputBuses.getReference(0) = juce::AudioChannelSet::mono();
        layout.outputBuses.getReference(0) = juce::AudioChannelSet::mono();
        check(proc.checkBusesLayoutSupported(layout), "mono accepted");
        layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
        check(!proc.checkBusesLayoutSupported(layout), "in and out must match");
    }
    {   /* the organism: techno felt harder and more driven than the pad */
        auto feel = [](float mix) {
            V0Processor proc;
            proc.prepareToPlay(48000, 800);
            V0Editor ed(proc);
            Signals s;
            juce::AudioBuffer<float> buf(2, 800);
            juce::MidiBuffer midi;
            for (int f = 0; f < 60 * 8; f++) {
                for (int i = 0; i < 800; i++) { float l, r; s.next(mix, l, r); buf.setSample(0, i, l); buf.setSample(1, i, r); }
                proc.processBlock(buf, midi);
                ed.frame(f / 60.0);
            }
            return std::make_pair(ed.organism.energy, ed.organism.hardness);
        };
        auto techno = feel(0.0f), pad = feel(1.0f);
        std::printf("    techno: energy %.2f hardness %.2f   pad: energy %.2f hardness %.2f\n", techno.first, techno.second, pad.first, pad.second);
        check(techno.first > pad.first + 0.2f, "techno feels more driven than the pad");
        check(techno.second > pad.second + 0.15f, "techno feels harder than the pad");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
