#pragma once

#include <cstddef>
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace sad::ui
{
inline juce::Image loadRenderedImage (const char* data, int size)
{
    return juce::ImageFileFormat::loadFrom (data, static_cast<std::size_t> (size));
}

inline const juce::Image& renderedModuleImage (const juce::String& id)
{
#define SAD_MODULE_ASSET(name) \
    if (id == #name) { static const auto image = loadRenderedImage (PluginAssets::name##_png, PluginAssets::name##_pngSize); return image; }
    SAD_MODULE_ASSET (noise)
    SAD_MODULE_ASSET (tune)
    SAD_MODULE_ASSET (pitch)
    SAD_MODULE_ASSET (eq)
    SAD_MODULE_ASSET (cheq)
    SAD_MODULE_ASSET (comp)
    SAD_MODULE_ASSET (sat)
    SAD_MODULE_ASSET (deess)
    SAD_MODULE_ASSET (doubler)
    SAD_MODULE_ASSET (delay)
    SAD_MODULE_ASSET (reverb)
    SAD_MODULE_ASSET (stereo)
    SAD_MODULE_ASSET (flanger)
    SAD_MODULE_ASSET (chorus)
    SAD_MODULE_ASSET (phaser)
    SAD_MODULE_ASSET (flangus)
    SAD_MODULE_ASSET (limiter)
#undef SAD_MODULE_ASSET
    static const juce::Image empty;
    return empty;
}

inline const juce::Image& renderedKnobImage()
{
    static const auto image = loadRenderedImage (PluginAssets::knob_png, PluginAssets::knob_pngSize);
    return image;
}
} // namespace sad::ui
