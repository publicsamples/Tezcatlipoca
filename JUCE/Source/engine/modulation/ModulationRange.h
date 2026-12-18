#pragma once
#include <juce_core/juce_core.h>

namespace quetz::modulation
{
// Amount is a signed fraction of the target's full physical range. Working
// in target units keeps a given depth independent of the parameter's skew.
inline float offsetTargetValue(const juce::NormalisableRange<float>& range, float base, float amount) noexcept
{
    return range.snapToLegalValue(juce::jlimit(range.start,range.end,base+amount*(range.end-range.start)));
}
}
