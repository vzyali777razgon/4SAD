#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace sad::ui
{
// Строки с кириллицей всегда проходят через tr8 (UTF-8 -> juce::String)
inline juce::String tr8 (const char* s) { return juce::String::fromUTF8 (s); }

enum class Pattern { Plain, Studs, Piano, Bumps, Rivets, Lava, Mesh, Clouds, Spots, Grain };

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
        { "tune",    "TUNE",    0xff222224, 0xff050506, 0xffd9a441, 0xfff0c46a, 0xff3a2a08, 0xff1a1a1a, 0xffe8c97a, Pattern::Piano,
          "SadTune: автотюн. Ключ, лад, скорость. Скорость 0 даёт эффект робота" },
        { "pitch",   "PITCH",   0xffc7b59b, 0xff79664f, 0xffe1d0b4, 0xfff4e8d4, 0xff51402f, 0xff514638, 0xfff0e2cb, Pattern::Grain,
          "SadPitch: сдвиг высоты и форманты отдельно друг от друга" },
        { "eq",      "EQ",      0xffd7c7a8, 0xff87785f, 0xffeee0c4, 0xfffff2d9, 0xff59472e, 0xff5a4b38, 0xff463a2a, Pattern::Bumps,
          "SadEQ: эквалайзер. Низ, середина и верх с живой кривой" },
        { "cheq",    "CH EQ",   0xffc9b58e, 0xff8c7958, 0xffe8d6ad, 0xfffff0d0, 0xff625035, 0xff66553a, 0xff493d2b, Pattern::Grain,
          "SadChEQ: канальный эквалайзер в духе большого пульта" },
        { "comp",    "COMP",    0xff9a9da3, 0xff4d5055, 0xff2a2c30, 0xffd8dbdf, 0xff23252a, 0xffff9a1f, 0xffeeeeee, Pattern::Rivets,
          "SadComp: компрессор. Выравнивает громкость вокала" },
        { "sat",     "SAT",     0xff2c1b15, 0xff0f0907, 0xffff6a1a, 0xffc2b2a6, 0xff1a0f0a, 0xff2b2b2e, 0xffe0d0c4, Pattern::Lava,
          "SadSat: сатурация. Плотность и тепло" },
        { "deess",   "DEES",    0xffdcdee0, 0xff8b8f95, 0xff6a6e74, 0xffe3c08c, 0xff6a4a22, 0xff2a2a2d, 0xff22242a, Pattern::Mesh,
          "SadDeEss: де-эссер. Убирает резкие «с» и «ш»" },
        { "doubler", "DOUBLER", 0xfff7b0aa, 0xffe5766f, 0xfffff0e6, 0xfffff4ea, 0xffb84a47, 0xfffff1e8, 0xff7a2e2c, Pattern::Plain,
          "SadDoubler: дубль голоса, шире и плотнее без перезаписи" },
        { "delay",   "DELAY",   0xff8a5939, 0xff3c2419, 0xffd19a61, 0xffffdfae, 0xff3b2114, 0xff6a4328, 0xffffe0b5, Pattern::Grain,
          "SadDelay: эхо в темп трека" },
        { "reverb",  "REVERB",  0xffe2d0ad, 0xffa88f68, 0xfff2dfb9, 0xfffff1d2, 0xff655036, 0xff806a4b, 0xff51412d, Pattern::Bumps,
          "SadReverb: ревербератор. Room, Plate, Chamber, Hall" },
        { "stereo",  "STEREO",  0xff34383e, 0xff101216, 0xff707984, 0xffe6e9ed, 0xff171a20, 0xff22262d, 0xffcbd0d8, Pattern::Mesh,
          "SadStereo: ширина стерео, низ остаётся по центру" },
        { "flanger", "FLANGER", 0xff5a4d8b, 0xff211d3d, 0xffb5a8f4, 0xffeeeaff, 0xff211b45, 0xff6556a8, 0xffe0dcff, Pattern::Rivets,
          "SadFlanger: реактивный свип, как в старых хитах" },
        { "chorus",  "CHORUS",  0xff79d9ee, 0xff176c9a, 0xffa4efff, 0xffe8fbff, 0xff10405c, 0xff246f91, 0xffe3faff, Pattern::Clouds,
          "SadChorus: утолщает голос расстроенными копиями" },
        { "phaser",  "PHASER",  0xff8a82aa, 0xff39334e, 0xffc0b7df, 0xfff2edff, 0xff29243d, 0xff756b9d, 0xffe7e1fa, Pattern::Rivets,
          "SadPhaser: плывущие вырезы по спектру" },
        { "flangus", "FLANGUS", 0xffb8d84b, 0xff4c6418, 0xffe2ff75, 0xfff4ffce, 0xff31440d, 0xff5e7d20, 0xffefffb8, Pattern::Lava,
          "SadFlangus: ансамбль между хорусом и флэнджером" },
        { "limiter", "LIMITER", 0xff44464a, 0xff151619, 0xffe3b82f, 0xffffdf5a, 0xff17181b, 0xff24262a, 0xffffe7a0, Pattern::Rivets,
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
    juce::Font font (juce::FontOptions (height, juce::Font::bold));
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
                g.setColour (juce::Colour (0xfff4f1ea));
                g.fillRoundedRectangle (k, 3.f);
            }
            for (int i = 0; i < whites - 1; ++i)
                if (i % 7 != 2 && i % 7 != 6)
                {
                    juce::Rectangle<float> b (kb.getX() + (float) (i + 1) * kw - kw * 0.3f, kb.getY(), kw * 0.6f, kb.getHeight() * 0.6f);
                    g.setColour (juce::Colour (0xff0a0a0a));
                    g.fillRoundedRectangle (b, 2.f);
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
    }
}

inline void paintPedalBody (juce::Graphics& g, juce::Rectangle<float> r, const Skin& s, bool mini = false)
{
    const float corner = mini ? 7.f : 23.f;
    juce::Path body;
    body.addRoundedRectangle (r, corner);

    if (! mini)
        juce::DropShadow (juce::Colours::black.withAlpha (0.72f), 25, { 0, 12 }).drawForPath (g, body);

    // Cast-metal shell: dark side wall, top bevel and inset faceplate.
    g.setGradientFill (juce::ColourGradient (juce::Colour (s.trim).darker (0.62f), r.getX(), r.getY(),
                                             juce::Colour (s.bottom).darker (0.35f), r.getX(), r.getBottom(), false));
    g.fillPath (body);

    auto face = r.reduced (mini ? 1.5f : 5.f);
    juce::Path facePath;
    facePath.addRoundedRectangle (face, mini ? 6.f : 19.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (s.top).brighter (0.10f), face.getX(), face.getY(),
                                             juce::Colour (s.bottom), face.getX(), face.getBottom(), false));
    g.fillPath (facePath);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (facePath);
        paintPattern (g, face, s, mini);

        // Soft studio reflection across the upper half of the enclosure.
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (mini ? 0.12f : 0.19f),
                                                 face.getX(), face.getY(),
                                                 juce::Colours::white.withAlpha (0.0f),
                                                 face.getX(), face.getY() + face.getHeight() * 0.43f, false));
        g.fillRect (face.withHeight (face.getHeight() * 0.48f));

        if (! mini)
        {
            // Fine brushed-metal grain.
            g.setColour (juce::Colours::white.withAlpha (0.025f));
            for (float y = face.getY() + 2.f; y < face.getBottom(); y += 4.f)
                g.drawHorizontalLine ((int) y, face.getX() + 8.f, face.getRight() - 8.f);
        }
    }

    if (! mini)
    {
        // Raised inner lip and a hairline highlight make the casing read as a real pedal.
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.strokePath (facePath, juce::PathStrokeType (4.f));
        g.setColour (juce::Colours::white.withAlpha (0.20f));
        g.strokePath (facePath, juce::PathStrokeType (1.f),
                      juce::AffineTransform::translation (0.f, -1.f));

        // Four recessed enclosure screws, each with a metallic head and slot.
        const float inset = 14.f, screw = 5.2f;
        const juce::Point<float> screws[] = {
            { r.getX() + inset, r.getY() + inset },
            { r.getRight() - inset, r.getY() + inset },
            { r.getX() + inset, r.getBottom() - inset },
            { r.getRight() - inset, r.getBottom() - inset }
        };
        for (auto p : screws)
        {
            g.setColour (juce::Colours::black.withAlpha (0.52f));
            g.fillEllipse (p.x - screw, p.y - screw + 1.f, screw * 2.f, screw * 2.f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe5e7eb), p.x - screw, p.y - screw,
                                                     juce::Colour (0xff555a61), p.x + screw, p.y + screw, true));
            g.fillEllipse (p.x - screw + 0.7f, p.y - screw + 0.7f, screw * 2.f - 1.4f, screw * 2.f - 1.4f);
            g.setColour (juce::Colour (0xff34373d).withAlpha (0.9f));
            g.drawLine (p.x - 2.2f, p.y + 2.2f, p.x + 2.2f, p.y - 2.2f, 1.1f);
        }
    }
    else
    {
        g.setColour (juce::Colour (s.trim).withAlpha (0.9f));
        g.strokePath (facePath, juce::PathStrokeType (0.8f));
    }

    g.setColour (juce::Colour (s.trim).withAlpha (mini ? 0.85f : 0.95f));
    g.strokePath (body, juce::PathStrokeType (mini ? 1.f : 2.f));
}
} // namespace sad::ui
