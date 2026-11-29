/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
/* V0LN4 as pictures, without a DAW: techno and a soft pad are played into it, frame by frame as in the window.
 *   v0_render <folder>          stills: one, two and four constructions, every style, with techno and with the pad
 *   v0_render <folder> film     also film/0000.png ...: four channels, techno that turns into the pad (15 s at 30 fps)
 */
#include "PluginEditor.h"
#include "signals.h"
#include <iostream>

static constexpr double SR = 48000.0;
static constexpr int FPS = 30, BLOCK = (int)(SR / FPS);

struct Run
{
    V0Processor proc;
    std::unique_ptr<V0Editor> ed;
    Signals sig;
    double t = 0.0;
    juce::AudioBuffer<float> buf{ 2, BLOCK };
    juce::MidiBuffer midi;

    Run(int w, int h)
    {
        proc.prepareToPlay(SR, BLOCK);
        proc.uiW = w;
        proc.uiH = h;
        ed = std::make_unique<V0Editor>(proc);
        ed->setSize(w, h);
    }
    void set(const char *id, float v) { proc.set(id, v); }
    /* one frame: its sound, then the window's frame and paint */
    juce::Image frame(float mix)
    {
        for (int i = 0; i < BLOCK; i++) { float l, r; sig.next(mix, l, r); buf.setSample(0, i, l); buf.setSample(1, i, r); }
        proc.processBlock(buf, midi);
        t += 1.0 / FPS;
        ed->frame(t);
        return ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
    }
    juce::Image play(float mix, double seconds)
    {
        juce::Image img;
        for (int f = 0; f < (int)(seconds * FPS); f++) img = frame(mix);
        return img;
    }
};

static void save(const juce::Image &img, const juce::File &f)
{
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat png;
    if (!png.writeImageToStream(img, os)) std::cerr << "could not write " << f.getFullPathName() << "\n";
    else std::cout << "wrote " << f.getFileName() << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
}

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shots");
    bool film = argc > 2 && juce::String(argv[2]) == "film";
    dir.createDirectory();

    struct Shot { const char *name; int view, style; float mix; };
    const Shot shots[] = {
        { "one-techno", 0, v0::STY_RODCHENKO, 0.0f }, { "one-pad", 0, v0::STY_RODCHENKO, 1.0f },
        { "two-techno", 1, 0, 0.0f }, { "four-techno", 2, 0, 0.0f }, { "four-pad", 2, 0, 1.0f },
        { "style-malevich", 0, v0::STY_MALEVICH, 0.0f }, { "style-tatlin", 0, v0::STY_TATLIN, 0.0f }, { "style-lissitzky", 0, v0::STY_LISSITZKY, 1.0f },
    };
    for (auto &s : shots) {
        Run r(1280, 720);
        r.set("view", (float)s.view);
        r.set("focus", 0);
        r.set("style1", (float)s.style);
        save(r.play(s.mix, 7.0), dir.getChildFile(juce::String(s.name) + ".png"));
    }
    if (film) {
        auto fd = dir.getChildFile("film");
        fd.deleteRecursively();
        fd.createDirectory();
        Run r(1280, 720);
        r.set("view", 2);
        int n = 0;
        auto shot = [&](float mix) {
            auto img = r.frame(mix);
            juce::File f = fd.getChildFile(juce::String(n++).paddedLeft('0', 4) + ".png");
            juce::FileOutputStream os(f);
            juce::PNGImageFormat().writeImageToStream(img, os);
        };
        for (int f = 0; f < 6 * FPS; f++) shot(0.0f);                                  /* techno */
        for (int f = 0; f < 3 * FPS; f++) shot((float)f / (3.0f * FPS));                /* it turns */
        for (int f = 0; f < 6 * FPS; f++) shot(1.0f);                                  /* the pad */
        r.set("view", 0);
        for (int f = 0; f < 4 * FPS; f++) shot(1.0f);                                  /* the pad, constructed */
        for (int f = 0; f < 5 * FPS; f++) shot(0.0f);                                  /* techno, constructed */
        std::cout << "film: " << n << " frames\n";
    }
    return 0;
}
