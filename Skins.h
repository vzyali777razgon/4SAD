#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace sad::ui
{
// Строки с кириллицей всегда проходят через tr8 (UTF-8 -> juce::String)
inline juce::String tr8 (const char* s) { return juce::String::fromUTF8 (s); }

inline juce::Font studioFont (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height).withName ("Bahnschrift")
                                            .withStyle (bold ? "Bold" : "Regular"));
}

enum class Pattern { Plain, Studs, Piano, Bumps, Rivets, Lava, Mesh, Clouds, Spots, Grain,
                     Sand, Echo, Wave, Orbit, Circuit, Chrome };

struct Skin
{
    const char* id;
    const char* title;
    juce::uint32 top, bottom, trim, titleFill, titleOutline, knob, label;
    Pattern pattern;
    const char* hint;
};

inline const Skin& skinFor (const juce::String& id)
{
    static const Skin skins[] =
    {
        { "noise",   "NOISE",   0xff3d3d42, 0xff151517, 0xff5a5a60, 0xffeeeef0, 0xff0d0d0f, 0xff1c1c1f, 0xffd0d0d4, Pattern::Studs,
          "SadNoise: шумодав. Убирает шум и комнату в паузах между словами" },
        { "tune",    "TUNE",    0xff27243a, 0xff080611, 0xff9a7cff, 0xffd9ceff, 0xff32245c, 0xff17121f, 0xfff1ecff, Pattern::Piano,
          "SadTune: автотюн. Ключ, лад, скорость. Скорость 0 даёт эффект робота" },
        { "pitch",   "PITCH",   0xff2d1e48, 0xff12091f, 0xff9f6cff, 0xffd9baff, 0xff4a286f, 0xff24143a, 0xffeee1ff, Pattern::Orbit,
          "SadPitch: сдвиг высоты с плавной формой перехода" },
        { "eq",      "EQ",      0xffe9cd9d, 0xffc7a169, 0xff8f6e3c, 0xfff7e6c4, 0xff7a5a2c, 0xff4a3220, 0xff5a4020, Pattern::Sand,
          "SadEQ: эквалайзер. Низ, середина и верх с живой кривой" },
        { "cheq",    "CH EQ",   0xff8a9886, 0xff4c5849, 0xff77b255, 0xffe4ecd9, 0xff2f3a2d, 0xff2c3a2a, 0xffe4ecd9, Pattern::Circuit,
          "SadChEQ: канальный эквалайзер в духе большого пульта" },
        { "comp",    "COMP",    0xff9a9da3, 0xff4d5055, 0xff2a2c30, 0xffd8dbdf, 0xff23252a, 0xffff9a1f, 0xffeeeeee, Pattern::Rivets,
          "SadComp: компрессор. Выравнивает громкость вокала" },
        { "sat",     "SAT",     0xff2c1b15, 0xff0f0907, 0xffff6a1a, 0xffc2b2a6, 0xff1a0f0a, 0xff2b2b2e, 0xffe0d0c4, Pattern::Lava,
          "SadSat: сатурация. Плотность и тепло" },
        { "deess",   "DEES",    0xffdcdee0, 0xff8b8f95, 0xff6a6e74, 0xffe3c08c, 0xff6a4a22, 0xff2a2a2d, 0xff22242a, Pattern::Mesh,
          "SadDeEss: де-эссер. Убирает резкие «с» и «ш»" },
        { "doubler", "DOUBLER", 0xfff7b0aa, 0xffe5766f, 0xfffff0e6, 0xfffff4ea, 0xffb84a47, 0xfffff1e8, 0xff7a2e2c, Pattern::Echo,
          "SadDoubler: дубль голоса, шире и плотнее без перезаписи" },
        { "delay",   "DELAY",   0xfff3e7ca, 0xffd6c196, 0xffb39560, 0xfffff6dc, 0xff8a6a3a, 0xffc9ab7a, 0xff5a4426, Pattern::Echo,
          "SadDelay: эхо в темп трека" },
        { "reverb",  "REVERB",  0xffefe2ff, 0xffbfa6f4, 0xffa88be8, 0xffffffff, 0xff8f6ad8, 0xff8e5cf0, 0xff5a3aa8, Pattern::Clouds,
          "SadReverb: ревербератор. Room, Plate, Chamber, Hall" },
        { "stereo",  "STEREO",  0xff35c9ea, 0xff0b8fbc, 0xff7fe3f7, 0xffffa733, 0xff7a2c00, 0xff1a7fe0, 0xffffffff, Pattern::Orbit,
          "SadStereo: ширина стерео, низ остаётся по центру" },
        { "flanger", "FLANGER", 0xffffdf4a, 0xfff2b705, 0xffffefa0, 0xfffff6c8, 0xff8a6200, 0xffe08a00, 0xff6a4a00, Pattern::Wave,
          "SadFlanger: реактивный свип, как в старых хитах" },
        { "chorus",  "CHORUS",  0xfff4f0e8, 0xffd0c9bb, 0xff8a8578, 0xffffffff, 0xff3a3a3a, 0xff4a4a4a, 0xff3a3a3a, Pattern::Spots,
          "SadChorus: утолщает голос расстроенными копиями" },
        { "phaser",  "PHASER",  0xffdcd8ec, 0xffa79fc7, 0xff8a82b0, 0xffffffff, 0xff6a62a0, 0xff7a6fd0, 0xff4a4478, Pattern::Orbit,
          "SadPhaser: плывущие вырезы по спектру" },
        { "flangus", "FLANGUS", 0xffff6b74, 0xffc41e3a, 0xffffa0a8, 0xffffe3e6, 0xff7a0f24, 0xff3a0a14, 0xffffe3e6, Pattern::Circuit,
          "SadFlangus: ансамбль между хорусом и флэнджером" },
        { "limiter", "LIMITER", 0xffece6d2, 0xffbfb797, 0xff8d8668, 0xff3a3a3a, 0xffece6d2, 0xff3a3a3a, 0xff3a3a3a, Pattern::Chrome,
          "SadLimiter: лимитер. Громко и без перегруза" },
    };

    for (const auto& s : skins)
        if (id == s.id)
            return s;
    return skins[0];
}

// «Надутые» буквы: контур + заливка
inline void drawChunkyText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                            float height, juce::Colour fill, juce::Colour outline)
{
    juce::Font font (juce::FontOptions (height).withName ("Bahnschrift").withStyle ("Bold"));
    juce::GlyphArrangement ga;
    ga.addFittedText (font, text, area.getX(), area.getY(), area.getWidth(), area.getHeight(),
                      juce::Justification::centred, 1);
    juce::Path p;
    ga.createPath (p);

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillPath (p, juce::AffineTransform::translation (0.f, height * 0.09f));
    g.setColour (outline);
    g.strokePath (p, juce::PathStrokeType (juce::jmax (1.0f, height * 0.14f), juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded));
    g.setColour (fill);
    g.fillPath (p);
}

inline void paintPattern (juce::Graphics& g, juce::Rectangle<float> r, const Skin& s, bool mini)
{
    juce::Random rng (juce::String (s.id).hashCode());
    const float w = r.getWidth(), h = r.getHeight();

    switch (s.pattern)
    {
        case Pattern::Plain: break;

        case Pattern::Studs:
        {
            const float step = mini ? 8.f : 24.f;
            for (float y = r.getY(); y < r.getBottom(); y += step)
                for (float x = r.getX(); x < r.getRight(); x += step)
                {
                    juce::Path d;
                    d.startNewSubPath (x + step * 0.5f, y + 2.f);
                    d.lineTo (x + step - 2.f, y + step * 0.5f);
                    d.lineTo (x + step * 0.5f, y + step - 2.f);
                    d.lineTo (x + 2.f, y + step * 0.5f);
                    d.closeSubPath();
                    g.setColour (juce::Colours::white.withAlpha (0.07f));
                    g.fillPath (d);
                    g.setColour (juce::Colours::black.withAlpha (0.45f));
                    g.strokePath (d, juce::PathStrokeType (1.2f));
                }
            break;
        }

        case Pattern::Piano:
        {
            if (mini) break;
            auto kb = r.withTrimmedTop (h * 0.76f).reduced (12.f, 10.f);
            const int whites = 8;
            const float kw = kb.getWidth() / (float) whites;
            for (int i = 0; i < whites; ++i)
            {
                auto k = juce::Rectangle<float> (kb.getX() + (float) i * kw, kb.getY(), kw, kb.getHeight()).reduced (1.f, 0.f);
                g.setColour (juce::Colours::black.withAlpha (0.32f));
                g.fillRoundedRectangle (k.translated (0.f, 2.f), 3.f);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffffff), k.getX(), k.getY(),
                                                         juce::Colour (0xffc7c4c0), k.getRight(), k.getBottom(), false));
                g.fillRoundedRectangle (k, 3.f);
                g.setColour (juce::Colours::white.withAlpha (0.6f));
                g.drawLine (k.getX() + 2.f, k.getY() + 2.f, k.getRight() - 2.f, k.getY() + 2.f, 1.f);
            }
            for (int i = 0; i < whites - 1; ++i)
                if (i % 7 != 2 && i % 7 != 6)
                {
                    juce::Rectangle<float> b (kb.getX() + (float) (i + 1) * kw - kw * 0.3f, kb.getY(), kw * 0.6f, kb.getHeight() * 0.6f);
                    g.setColour (juce::Colours::black.withAlpha (0.55f));
                    g.fillRoundedRectangle (b.translated (1.f, 2.f), 2.f);
                    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff46464c), b.getX(), b.getY(),
                                                             juce::Colour (0xff070709), b.getRight(), b.getBottom(), false));
                    g.fillRoundedRectangle (b, 2.f);
                    g.setColour (juce::Colours::white.withAlpha (0.18f));
                    g.drawLine (b.getX() + 2.f, b.getY() + 1.f, b.getRight() - 2.f, b.getY() + 1.f, 0.8f);
                }
            break;
        }

        case Pattern::Bumps:
            for (int i = 0; i < (mini ? 20 : 120); ++i)
            {
                const float rad = (mini ? 2.f : 3.f) + rng.nextFloat() * (mini ? 3.f : 9.f);
                const float x = r.getX() + rng.nextFloat() * w, y = r.getY() + rng.nextFloat() * h;
                g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.06f + rng.nextFloat() * 0.06f));
                g.fillEllipse (x - rad, y - rad, rad * 2.f, rad * 2.f);
            }
            break;

        case Pattern::Rivets:
        {
            const float m = mini ? 6.f : 16.f, d = mini ? 3.f : 9.f;
            for (auto p : { juce::Point<float> (r.getX() + m, r.getY() + m), juce::Point<float> (r.getRight() - m, r.getY() + m),
                            juce::Point<float> (r.getX() + m, r.getBottom() - m), juce::Point<float> (r.getRight() - m, r.getBottom() - m) })
            {
                g.setColour (juce::Colours::black.withAlpha (0.5f));
                g.fillEllipse (p.x - d / 2.f + 1.f, p.y - d / 2.f + 1.f, d, d);
                g.setColour (juce::Colour (0xffb9bcc2));
                g.fillEllipse (p.x - d / 2.f, p.y - d / 2.f, d, d);
                g.setColour (juce::Colour (0xff55585e));
                g.drawLine (p.x - d / 3.f, p.y, p.x + d / 3.f, p.y, 1.f);
            }
            break;
        }

        case Pattern::Lava:
        {
            for (int i = 0; i < (mini ? 3 : 9); ++i)
            {
                juce::Path crack;
                float x = r.getX() + rng.nextFloat() * w, y = r.getY() + rng.nextFloat() * h;
                crack.startNewSubPath (x, y);
                for (int k = 0; k < 4; ++k)
                {
                    x += (rng.nextFloat() - 0.5f) * w * 0.3f;
                    y += (rng.nextFloat() - 0.2f) * h * 0.12f;
                    crack.lineTo (x, y);
                }
                g.setColour (juce::Colour (0xffff6a1a).withAlpha (0.35f));
                g.strokePath (crack, juce::PathStrokeType (mini ? 2.f : 5.f));
                g.setColour (juce::Colour (0xffffb347).withAlpha (0.9f));
                g.strokePath (crack, juce::PathStrokeType (mini ? 0.8f : 1.6f));
            }
            juce::Path rim;
            rim.addRoundedRectangle (r.reduced (3.f), mini ? 6.f : 24.f);
            g.setColour (juce::Colour (0xffff6a1a).withAlpha (0.25f));
            g.strokePath (rim, juce::PathStrokeType (mini ? 4.f : 12.f));
            g.setColour (juce::Colour (0xffffa040).withAlpha (0.8f));
            g.strokePath (rim, juce::PathStrokeType (mini ? 1.f : 2.5f));
            break;
        }

        case Pattern::Mesh:
        {
            const float step = mini ? 4.f : 8.f;
            auto grill = r.withHeight (h * 0.32f);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            for (float y = grill.getY() + 4.f; y < grill.getBottom(); y += step)
                for (float x = grill.getX() + 4.f; x < grill.getRight(); x += step)
                    g.fillEllipse (x, y, step * 0.4f, step * 0.4f);
            break;
        }

        case Pattern::Clouds:
            for (int i = 0; i < (mini ? 14 : 46); ++i)
            {
                const float t = rng.nextFloat() * 4.f;
                float x, y;
                if      (t < 1.f) { x = r.getX() + t * w;               y = r.getY(); }
                else if (t < 2.f) { x = r.getRight();                   y = r.getY() + (t - 1.f) * h; }
                else if (t < 3.f) { x = r.getRight() - (t - 2.f) * w;   y = r.getBottom(); }
                else              { x = r.getX();                       y = r.getBottom() - (t - 3.f) * h; }
                const float rad = (mini ? 4.f : 12.f) + rng.nextFloat() * (mini ? 4.f : 12.f);
                g.setColour (juce::Colours::white.withAlpha (0.55f));
                g.fillEllipse (x - rad, y - rad, rad * 2.f, rad * 2.f);
            }
            break;

        case Pattern::Spots:
            for (int i = 0; i < (mini ? 6 : 14); ++i)
            {
                const float rw = (mini ? 3.f : 10.f) + rng.nextFloat() * (mini ? 4.f : 22.f);
                const float rh = rw * (0.6f + rng.nextFloat() * 0.6f);
                const float x = r.getX() + rng.nextFloat() * w, y = r.getY() + rng.nextFloat() * h;
                g.setColour (juce::Colour (0xff2b2b2b).withAlpha (0.85f));
                g.fillEllipse (x - rw, y - rh, rw * 2.f, rh * 2.f);
            }
            break;

        case Pattern::Grain:
            for (float y = r.getY(); y < r.getBottom(); y += (mini ? 4.f : 9.f))
            {
                g.setColour (juce::Colours::black.withAlpha (0.08f + rng.nextFloat() * 0.07f));
                g.drawLine (r.getX(), y + rng.nextFloat() * 3.f, r.getRight(), y + rng.nextFloat() * 3.f, 1.f);
            }
            break;

        case Pattern::Sand:
            for (int i = 0; i < (mini ? 3 : 7); ++i)
            {
                const float y = r.getY() + h * (0.35f + (float) i * 0.1f);
                juce::Path dune;
                dune.startNewSubPath (r.getX(), y + h * 0.12f);
                dune.cubicTo (r.getX() + w * 0.25f, y - h * 0.08f,
                              r.getX() + w * 0.45f, y + h * 0.22f,
                              r.getX() + w * 0.66f, y + h * 0.07f);
                dune.cubicTo (r.getX() + w * 0.82f, y - h * 0.06f,
                              r.getX() + w * 0.91f, y + h * 0.15f,
                              r.getRight(), y + h * 0.02f);
                g.setColour ((i % 2 == 0 ? juce::Colours::white : juce::Colours::black)
                                 .withAlpha (mini ? 0.08f : 0.11f));
                g.strokePath (dune, juce::PathStrokeType (mini ? 1.f : 2.f));
            }
            break;

        case Pattern::Echo:
        {
            const auto c = juce::Point<float> (r.getX() + w * 0.18f, r.getCentreY());
            for (int i = 5; i >= 0; --i)
            {
                const float radius = (mini ? 5.f : 18.f) + (float) i * (mini ? 5.f : 17.f);
                juce::Path ring;
                ring.addCentredArc (c.x, c.y, radius, radius * 0.72f, 0.f,
                                    -juce::MathConstants<float>::halfPi,
                                    juce::MathConstants<float>::halfPi, true);
                g.setColour (juce::Colour (s.trim).withAlpha (0.035f + 0.012f * (float) (5 - i)));
                g.strokePath (ring, juce::PathStrokeType (mini ? 1.f : 2.f));
            }
            break;
        }

        case Pattern::Wave:
        {
            for (int row = 0; row < (mini ? 2 : 5); ++row)
            {
                juce::Path wave;
                const float mid = r.getY() + h * (0.2f + 0.15f * (float) row);
                for (int i = 0; i <= 48; ++i)
                {
                    const float x = r.getX() + w * (float) i / 48.f;
                    const float y = mid + std::sin ((float) i * 0.19f + (float) row * 0.7f)
                                          * h * (mini ? 0.035f : 0.08f);
                    if (i == 0) wave.startNewSubPath (x, y);
                    else        wave.lineTo (x, y);
                }
                g.setColour (juce::Colour (s.trim).withAlpha (mini ? 0.09f : 0.12f));
                g.strokePath (wave, juce::PathStrokeType (mini ? 1.f : 2.f));
            }
            break;
        }

        case Pattern::Orbit:
        {
            const auto c = juce::Point<float> (r.getX() + w * 0.72f, r.getY() + h * 0.42f);
            for (int i = 0; i < (mini ? 3 : 7); ++i)
            {
                juce::Path orbit;
                orbit.addCentredArc (c.x, c.y, w * (0.12f + i * 0.055f),
                                     h * (0.09f + i * 0.045f), (float) i * 0.24f,
                                     0.f, juce::MathConstants<float>::twoPi, true);
                g.setColour (juce::Colour (s.trim).withAlpha (mini ? 0.08f : 0.11f));
                g.strokePath (orbit, juce::PathStrokeType (mini ? 0.8f : 1.8f));
            }
            g.setColour (juce::Colour (s.trim).withAlpha (mini ? 0.15f : 0.24f));
            g.fillEllipse (c.x - (mini ? 2.f : 5.f), c.y - (mini ? 2.f : 5.f),
                           mini ? 4.f : 10.f, mini ? 4.f : 10.f);
            break;
        }

        case Pattern::Circuit:
        {
            const int rows = mini ? 3 : 8;
            for (int i = 0; i < rows; ++i)
            {
                const float y = r.getY() + h * ((float) i + 0.5f) / (float) rows;
                const float x0 = r.getX() + w * (0.08f + rng.nextFloat() * 0.25f);
                const float x1 = r.getX() + w * (0.58f + rng.nextFloat() * 0.28f);
                const float x2 = r.getX() + w * (0.86f + rng.nextFloat() * 0.1f);
                juce::Path trace;
                trace.startNewSubPath (x0, y);
                trace.lineTo (x0 + (x1 - x0) * 0.35f, y);
                trace.lineTo (x0 + (x1 - x0) * 0.35f, y + (i % 2 == 0 ? h : -h) * 0.08f);
                trace.lineTo (x1, y + (i % 2 == 0 ? h : -h) * 0.08f);
                trace.lineTo (x1, y);
                trace.lineTo (x2, y);
                g.setColour (juce::Colour (s.trim).withAlpha (mini ? 0.12f : 0.17f));
                g.strokePath (trace, juce::PathStrokeType (mini ? 0.8f : 1.6f));
                g.fillEllipse (x2 - (mini ? 1.f : 2.f), y - (mini ? 1.f : 2.f),
                               mini ? 2.f : 4.f, mini ? 2.f : 4.f);
            }
            break;
        }

        case Pattern::Chrome:
            for (float x = r.getX() - h; x < r.getRight(); x += (mini ? 5.f : 13.f))
            {
                g.setColour (juce::Colours::white.withAlpha (mini ? 0.035f : 0.045f));
                g.drawLine (x, r.getBottom(), x + h, r.getY(), mini ? 0.6f : 1.2f);
                g.setColour (juce::Colours::black.withAlpha (mini ? 0.025f : 0.035f));
                g.drawLine (x + 2.f, r.getBottom(), x + h + 2.f, r.getY(), mini ? 0.5f : 0.8f);
            }
            break;
    }
}

inline void paintPedalBody (juce::Graphics& g, juce::Rectangle<float> r, const Skin& s, bool mini = false)
{
    const float corner = mini ? 7.f : 26.f;
    juce::Path body;
    body.addRoundedRectangle (r, corner);

    if (! mini)
        juce::DropShadow (juce::Colours::black.withAlpha (0.55f), 22, { 0, 10 }).drawForPath (g, body);

    auto casing = juce::ColourGradient (juce::Colour (s.top).brighter (0.45f), r.getX(), r.getY(),
                                        juce::Colour (s.bottom).darker (0.35f), r.getX(), r.getBottom(), false);
    casing.addColour (0.16, juce::Colour (s.top).brighter (0.2f));
    casing.addColour (0.48, juce::Colour (s.top));
    casing.addColour (0.86, juce::Colour (s.bottom).brighter (0.12f));
    g.setGradientFill (casing);
    g.fillPath (body);

    auto face = r.reduced (mini ? 2.f : 6.f);
    juce::Path facePath;
    facePath.addRoundedRectangle (face, mini ? 5.f : corner - 6.f);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (facePath);
        auto surface = juce::ColourGradient (juce::Colour (s.top).brighter (0.1f), face.getX(), face.getY(),
                                             juce::Colour (s.bottom), face.getRight(), face.getBottom(), false);
        surface.addColour (0.42, juce::Colour (s.top).darker (0.08f));
        g.setGradientFill (surface);
        g.fillRect (face);
        paintPattern (g, face, s, mini);

        auto gloss = juce::ColourGradient (juce::Colours::white.withAlpha (0.2f), face.getX(), face.getY(),
                                           juce::Colours::white.withAlpha (0.0f), face.getX(), face.getY() + face.getHeight() * 0.32f, false);
        gloss.addColour (0.38, juce::Colours::white.withAlpha (0.055f));
        g.setGradientFill (gloss);
        g.fillRoundedRectangle (face, mini ? 5.f : corner - 6.f);

        if (! mini)
        {
            juce::Path reflected;
            reflected.startNewSubPath (face.getX() + face.getWidth() * 0.56f, face.getY());
            reflected.lineTo (face.getX() + face.getWidth() * 0.72f, face.getY());
            reflected.lineTo (face.getX() + face.getWidth() * 0.42f, face.getBottom());
            reflected.lineTo (face.getX() + face.getWidth() * 0.28f, face.getBottom());
            reflected.closeSubPath();
            g.setColour (juce::Colours::white.withAlpha (0.025f));
            g.fillPath (reflected);
        }
    }

    g.setColour (juce::Colour (s.trim));
    g.strokePath (body, juce::PathStrokeType (mini ? 1.f : 4.f));

    if (! mini)
    {
        g.setColour (juce::Colours::white.withAlpha (0.42f));
        g.strokePath (body, juce::PathStrokeType (1.f), juce::AffineTransform::translation (0.f, -1.5f));
        g.setColour (juce::Colour (s.trim).darker (0.65f).withAlpha (0.8f));
        g.strokePath (facePath, juce::PathStrokeType (2.f));
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.strokePath (facePath, juce::PathStrokeType (0.8f), juce::AffineTransform::translation (0.f, -1.f));

        juce::Path lowerEdge;
        lowerEdge.startNewSubPath (r.getX() + corner, r.getBottom() - 3.f);
        lowerEdge.lineTo (r.getRight() - corner, r.getBottom() - 3.f);
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.strokePath (lowerEdge, juce::PathStrokeType (2.f));
    }
}

inline void paintFastener (juce::Graphics& g, juce::Point<float> centre, float diameter, juce::Colour metal)
{
    const auto head = juce::Rectangle<float> (diameter, diameter).withCentre (centre);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (head.translated (0.f, 1.5f).expanded (1.f));
    g.setGradientFill (juce::ColourGradient (metal.brighter (0.65f), head.getX(), head.getY(),
                                             metal.darker (0.75f), head.getRight(), head.getBottom(), false));
    g.fillEllipse (head);
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawEllipse (head.reduced (0.6f), 0.8f);
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawLine (centre.x - diameter * 0.23f, centre.y + diameter * 0.08f,
                centre.x + diameter * 0.23f, centre.y - diameter * 0.08f, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawLine (centre.x - diameter * 0.2f, centre.y + diameter * 0.17f,
                centre.x + diameter * 0.2f, centre.y + diameter * 0.01f, 0.5f);
}
} // namespace sad::ui
