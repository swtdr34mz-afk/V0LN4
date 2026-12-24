/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (V0LN4) */
#include "Paper.h"
#include "BinaryData.h"
#include <cmath>
#include "SwtdPicture.h"

namespace v0
{
const Fonts &Fonts::get()
{
    /* made once and never freed on purpose: a static typeface freed while the host unloads the plugin (after JUCE
     * has shut down) can crash the host as it quits or removes V0LN4 */
    static Fonts *f = [] {
        auto *x = new Fonts();
        x->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
        x->sans = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        return x;
    }();
    return *f;
}

float jit(int i)
{
    static const std::vector<float> t = [] {
        std::vector<float> v(4096);
        juce::Random r(41);
        for (auto &x : v) x = r.nextFloat() - 0.5f;
        return v;
    }();
    return t[(size_t)(i & 4095)];
}

/* value noise: smooth, for the sheen and the fibres */
static float hash2(int x, int y, juce::uint32 s)
{
    juce::uint32 h = (juce::uint32)x * 374761393u + (juce::uint32)y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
static float vnoise(float x, float y, juce::uint32 s)
{
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float fx = x - (float)xi, fy = y - (float)yi;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = hash2(xi, yi, s), b = hash2(xi + 1, yi, s), c = hash2(xi, yi + 1, s), d = hash2(xi + 1, yi + 1, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

juce::Image makePaper(int w, int h, float scale, float patina, juce::Rectangle<float> visual,
                      const std::vector<juce::Rectangle<float>> &panels, juce::uint32 seed)
{
    const int W = juce::jmax(1, juce::roundToInt((float)w * scale)), H = juce::jmax(1, juce::roundToInt((float)h * scale));
    juce::Image img = swtd::picture(juce::Image::ARGB, W, H, true);
    juce::Random rnd((juce::int64)seed);
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        const float fw = (float)w, fh = (float)h;
        g.fillAll(col::paper);

        /* uneven exposure: cloudy darker and lighter areas, one lighter diagonal band */
        for (int i = 0; i < 34; i++) {
            float x = rnd.nextFloat() * fw, y = rnd.nextFloat() * fh, r = 50.0f + rnd.nextFloat() * fh * 0.5f;
            bool dark = rnd.nextBool();
            juce::ColourGradient cg(dark ? juce::Colour(0x3a06183a) : juce::Colour(0x164a86c4), x, y,
                                    juce::Colours::transparentBlack, x + r, y, true);
            g.setGradientFill(cg);
            g.fillEllipse(x - r, y - r, r * 2, r * 2);
        }
        juce::ColourGradient band(juce::Colours::transparentBlack, 0, fh, juce::Colours::transparentBlack, fw * 0.7f, 0, false);
        band.addColour(0.5, juce::Colour(0x166a9ad8));
        g.setGradientFill(band);
        g.fillAll();

        /* the grid, drawn by hand: minor every 16, major every 80, never quite straight */
        for (auto &p : panels) {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(p.toNearestInt());
            int n = 0;
            for (float x = p.getX() + 16.0f; x < p.getRight(); x += 16.0f, n++) {
                bool major = n % 5 == 4;
                g.setColour(col::faint.withAlpha(major ? 0.17f : 0.075f));
                g.drawLine(x + jit(n * 3) * 1.2f, p.getY(), x + jit(n * 3 + 1) * 1.2f, p.getBottom(), major ? 0.8f : 0.55f);
            }
            n = 0;
            for (float y = p.getY() + 16.0f; y < p.getBottom(); y += 16.0f, n++) {
                bool major = n % 5 == 4;
                g.setColour(col::faint.withAlpha(major ? 0.17f : 0.075f));
                g.drawLine(p.getX(), y + jit(n * 5 + 7) * 1.2f, p.getRight(), y + jit(n * 5 + 8) * 1.2f, major ? 0.8f : 0.55f);
            }
        }

        /* the edges faded by light (old blueprints pale towards the edges), a slight dark vignette inside */
        float fade = 0.10f + 0.28f * patina;
        for (int side = 0; side < 4; side++) {
            float d = juce::jmin(fw, fh) * (0.10f + 0.08f * rnd.nextFloat());
            juce::Rectangle<float> r = side == 0 ? juce::Rectangle<float>(0, 0, fw, d) : side == 1 ? juce::Rectangle<float>(0, fh - d, fw, d)
                                     : side == 2 ? juce::Rectangle<float>(0, 0, d, fh) : juce::Rectangle<float>(fw - d, 0, d, fh);
            juce::Point<float> a = side == 0 ? r.getTopLeft() : side == 1 ? r.getBottomLeft() : side == 2 ? r.getTopLeft() : r.getTopRight();
            juce::Point<float> b = side == 0 ? r.getBottomLeft() : side == 1 ? r.getTopLeft() : side == 2 ? r.getTopRight() : r.getTopLeft();
            juce::ColourGradient cg(juce::Colour(0xff9fb7c9).withAlpha(fade), a, juce::Colours::transparentBlack, b, false);
            g.setGradientFill(cg);
            g.fillRect(r);
        }
        juce::ColourGradient vg(juce::Colours::transparentBlack, fw * 0.5f, fh * 0.5f, juce::Colour(0x5a020a1e), 0, 0, true);
        g.setGradientFill(vg);
        g.fillAll();

        /* folds: the sheet was folded once (or twice) - a light ridge and its shadow, not quite straight */
        int folds = 1 + (patina > 0.45f ? 1 : 0) + (patina > 0.8f ? 1 : 0);
        for (int f = 0; f < folds; f++) {
            bool vert = f % 2 == 0;
            float at = (vert ? fw : fh) * (0.33f + 0.34f * rnd.nextFloat());
            float sk = (rnd.nextFloat() - 0.5f) * 14.0f;
            juce::Line<float> l = vert ? juce::Line<float>(at, 0, at + sk, fh) : juce::Line<float>(0, at, fw, at + sk);
            g.setColour(juce::Colour(0xffdfe8ff).withAlpha(0.07f + 0.05f * patina));
            g.drawLine(l, 1.4f);
            g.setColour(juce::Colour(0xff020a1c).withAlpha(0.22f + 0.1f * patina));
            g.drawLine(l.getStartX() + (vert ? 1.6f : 0), l.getStartY() + (vert ? 0 : 1.6f), l.getEndX() + (vert ? 1.6f : 0),
                       l.getEndY() + (vert ? 0 : 1.6f), 1.2f);
        }

        /* stains (only on the drawing's own area, never on the controls): a coffee ring, a water blot */
        auto inVisual = [&](float m) {
            return juce::Point<float>(visual.getX() + m + rnd.nextFloat() * (visual.getWidth() - 2 * m),
                                      visual.getY() + m + rnd.nextFloat() * (visual.getHeight() - 2 * m));
        };
        if (patina > 0.25f && visual.getWidth() > 200) {
            auto c = inVisual(70.0f);
            float r = 34.0f + rnd.nextFloat() * 20.0f;
            juce::Path ring;
            for (int i = 0; i <= 72; i++) {
                float a = (float)i / 72.0f * juce::MathConstants<float>::twoPi, rr = r + jit(i * 7 + 99) * 3.0f + std::sin(a * 3) * 1.5f;
                i ? ring.lineTo(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr) : ring.startNewSubPath(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr);
            }
            g.setColour(juce::Colour(0xff2a2418).withAlpha(0.16f * patina + 0.05f));
            g.strokePath(ring, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff2a2418).withAlpha(0.05f * patina));
            g.strokePath(ring, juce::PathStrokeType(9.0f));
        }
        if (patina > 0.5f && visual.getWidth() > 200) {
            auto c = inVisual(90.0f);
            juce::Path blot;
            float r = 40.0f + rnd.nextFloat() * 40.0f;
            for (int i = 0; i <= 48; i++) {
                float a = (float)i / 48.0f * juce::MathConstants<float>::twoPi, rr = r * (0.75f + 0.5f * vnoise(std::cos(a) * 1.5f + 3, std::sin(a) * 1.5f + 3, seed));
                i ? blot.lineTo(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr * 0.8f) : blot.startNewSubPath(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr * 0.8f);
            }
            blot.closeSubPath();
            g.setColour(juce::Colour(0xff06142e).withAlpha(0.10f));
            g.fillPath(blot);
            g.setColour(juce::Colour(0xff06142e).withAlpha(0.18f));
            g.strokePath(blot, juce::PathStrokeType(1.2f));
        }

        /* eraser smudges: lighter rubbed streaks */
        for (int i = 0; i < 3 + (int)(patina * 5); i++) {
            auto c = inVisual(30.0f);
            float len = 26.0f + rnd.nextFloat() * 50.0f, a = (rnd.nextFloat() - 0.5f) * 0.6f;
            g.setColour(juce::Colour(0xffcfdcf5).withAlpha(0.035f + 0.03f * rnd.nextFloat()));
            juce::Path p;
            p.startNewSubPath(c);
            p.lineTo(c.x + std::cos(a) * len, c.y + std::sin(a) * len);
            g.strokePath(p, juce::PathStrokeType(8.0f + rnd.nextFloat() * 10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        /* pin holes at the drawing's corners (with a little rust) */
        if (visual.getWidth() > 200) {
            for (auto c : { visual.getTopLeft().translated(14, 14), visual.getTopRight().translated(-14, 14),
                            visual.getBottomLeft().translated(14, -14), visual.getBottomRight().translated(-14, -14) }) {
                c += { jit((int)c.x) * 6.0f, jit((int)c.y) * 6.0f };
                g.setColour(juce::Colour(0xff6b3a1a).withAlpha(0.12f + 0.15f * patina));
                g.fillEllipse(c.x - 4.5f, c.y - 3.5f, 9.0f, 8.0f);
                g.setColour(juce::Colour(0xff030812).withAlpha(0.85f));
                g.fillEllipse(c.x - 1.3f, c.y - 1.3f, 2.6f, 2.6f);
                g.setColour(juce::Colour(0xffe8eefc).withAlpha(0.18f));
                g.drawEllipse(c.x - 2.2f, c.y - 2.2f, 4.4f, 4.4f, 0.6f);
            }
        }

        /* dust and a hair or two */
        int specks = 90 + (int)(260.0f * patina);
        for (int i = 0; i < specks; i++) {
            float x = rnd.nextFloat() * fw, y = rnd.nextFloat() * fh, s = 0.4f + rnd.nextFloat() * rnd.nextFloat() * 2.0f;
            g.setColour(rnd.nextFloat() < 0.7f ? juce::Colour(0xffe8efff).withAlpha(0.1f + rnd.nextFloat() * 0.35f)
                                               : juce::Colour(0xff020610).withAlpha(0.2f + rnd.nextFloat() * 0.3f));
            g.fillEllipse(x, y, s, s * (0.7f + 0.6f * rnd.nextFloat()));
        }
        for (int i = 0; i < 1 + (int)(patina * 2.5f); i++) {
            auto c = inVisual(20.0f);
            juce::Path hair;
            hair.startNewSubPath(c);
            float a = rnd.nextFloat() * 6.28f, l = 18.0f + rnd.nextFloat() * 30.0f;
            hair.quadraticTo(c.x + std::cos(a + 0.6f) * l * 0.6f, c.y + std::sin(a + 0.6f) * l * 0.6f, c.x + std::cos(a) * l, c.y + std::sin(a) * l);
            g.setColour(juce::Colour(0xff030814).withAlpha(0.35f));
            g.strokePath(hair, juce::PathStrokeType(0.5f));
        }
    }

    /* the grain, the fibres, and the lamp: a warm sheen top left that shows only where the paper catches it */
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
        juce::Random gr((juce::int64)seed * 7 + 3);
        const float lx = (float)W * 0.24f, ly = (float)H * 0.16f, lr = (float)juce::jmax(W, H) * 0.55f;
        const float ns = 1.0f / (36.0f * scale), fs = 1.0f / (2.2f * scale);
        for (int y = 0; y < H; y++) {
            auto *row = bd.getLinePointer(y);
            for (int x = 0; x < W; x++) {
                auto *px = reinterpret_cast<juce::PixelARGB *>(row + x * bd.pixelStride);
                float grain = (gr.nextFloat() - 0.5f) * 20.0f;
                float fibre = (vnoise((float)x * fs * 0.25f, (float)y * fs, seed + 5) - 0.5f) * 9.0f;
                float dx = ((float)x - lx) / lr, dy = ((float)y - ly) / lr;
                float lamp = juce::jmax(0.0f, 1.0f - std::sqrt(dx * dx + dy * dy));
                lamp = lamp * lamp * lamp;
                float sheen = vnoise((float)x * ns, (float)y * ns, seed + 11) * 0.7f + vnoise((float)x * ns * 3.1f, (float)y * ns * 3.1f, seed + 12) * 0.3f;
                sheen = juce::jlimit(0.0f, 1.0f, (sheen - 0.45f) * 2.0f);
                float l = lamp * sheen * 30.0f;
                auto ch = [&](juce::uint8 v, float add) { return (juce::uint8)juce::jlimit(0, 255, juce::roundToInt((float)v + grain + fibre + add)); };
                px->setARGB(255, ch(px->getRed(), l * 0.95f), ch(px->getGreen(), l * 0.9f), ch(px->getBlue(), l * 0.72f));
            }
        }
    }
    return img;
}

void chalk(juce::Graphics &g, const Pts &pts, juce::Colour c, float width, float spread, float alpha, int seed)
{
    if (pts.size() < 2) return;
    struct Pass { float w, a, j; int s; };
    const Pass passes[3] = { { width * 2.3f, 0.16f, spread * 1.3f, 977 }, { width, 0.85f, spread * 0.35f, 0 }, { width * 0.55f, 0.5f, spread * 0.8f, 331 } };
    for (int pi = 0; pi < 3; pi++) {
        const auto &p = passes[pi];
        if (pi == 2 && pts.size() > 260) break;   /* long lines: the grainy pass costs more than it shows */
        juce::Path path;
        for (size_t i = 0; i < pts.size(); i++) {
            int k = (int)i * 3 + p.s + seed * 131;
            juce::Point<float> q(pts[i].x + jit(k) * p.j * 2.0f, pts[i].y + jit(k + 1) * p.j * 2.0f);
            i ? path.lineTo(q) : path.startNewSubPath(q);
        }
        g.setColour(c.withMultipliedAlpha(p.a * alpha));
        g.strokePath(path, juce::PathStrokeType(p.w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void chalkLine(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float width, float spread, float alpha, int seed)
{
    int n = juce::jlimit(2, 24, (int)(a.getDistanceFrom(b) / 18.0f) + 2);
    Pts pts;
    for (int i = 0; i < n; i++) pts.push_back(a + (b - a) * ((float)i / (float)(n - 1)));
    chalk(g, pts, c, width, spread, alpha, seed);
}

void pencilCircle(juce::Graphics &g, juce::Point<float> c, float r, juce::Colour col, float width, int seed)
{
    juce::Path p;
    float start = jit(seed) * 6.28f;
    for (int i = 0; i <= 40; i++) {
        float a = start + (float)i / 36.0f * juce::MathConstants<float>::twoPi;   /* a little over a full turn */
        float rr = r * (1.0f + jit(seed + i * 5) * 0.12f + (float)i / 40.0f * 0.08f);
        juce::Point<float> q(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr * 0.92f);
        i ? p.lineTo(q) : p.startNewSubPath(q);
    }
    g.setColour(col);
    g.strokePath(p, juce::PathStrokeType(width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(col.withMultipliedAlpha(0.3f));
    g.strokePath(p, juce::PathStrokeType(width * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void dashed(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, float width, float dash, float gap)
{
    const float d[] = { dash, gap };
    g.setColour(c);
    g.drawDashedLine({ a, b }, d, 2, width);
}

void stamp(juce::Graphics &g, const juce::String &text, juce::Point<float> c, float angle, float height, juce::Colour col, float alpha, int seed)
{
    if (alpha <= 0.01f) return;
    juce::Graphics::ScopedSaveState ss(g);
    g.addTransform(juce::AffineTransform::rotation(angle).translated(c));
    auto f = Fonts::get().s(height);
    float tw = juce::GlyphArrangement::getStringWidth(f, text);
    juce::Rectangle<float> box(-tw * 0.5f - height * 0.6f, -height * 0.85f, tw + height * 1.2f, height * 1.7f);
    g.setColour(col.withAlpha(alpha * 0.9f));
    g.drawRect(box, 2.2f);
    g.drawRect(box.reduced(4.0f), 1.0f);
    g.setFont(f);
    /* uneven ink: each letter its own strength */
    juce::GlyphArrangement ga;
    ga.addLineOfText(f, text, -tw * 0.5f, height * 0.36f);
    for (int i = 0; i < ga.getNumGlyphs(); i++) {
        g.setColour(col.withAlpha(alpha * (0.62f + 0.38f * (jit(seed + i * 17) + 0.5f))));
        ga.getGlyph(i).draw(g);
    }
}

void dimension(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, const juce::String &text, juce::Colour c, float fontH)
{
    g.setColour(c);
    g.drawLine({ a, b }, 0.7f);
    auto n = (b - a);
    float len = n.getDistanceFromOrigin();
    if (len < 1) return;
    juce::Point<float> perp(-n.y / len * 4.0f, n.x / len * 4.0f);
    g.drawLine({ a - perp, a + perp }, 0.7f);
    g.drawLine({ b - perp, b + perp }, 0.7f);
    g.setFont(Fonts::get().m(fontH));
    auto mid = (a + b) * 0.5f;
    g.drawText(text, juce::Rectangle<float>(mid.x - 60, mid.y - fontH - 3, 120, fontH + 2), juce::Justification::centred);
}
} // namespace v0
