// Textos para o usuario em juce::String.
#pragma once

#include <juce_core/juce_core.h>

#include "params/Language.h"

inline juce::String utf8 (const char* s)                      { return juce::String::fromUTF8 (s); }
inline juce::String utf8 (const std::string& s)               { return juce::String::fromUTF8 (s.data(), (int) s.size()); }
inline juce::String say (const char* pt, const char* en)      { return juce::String::fromUTF8 (es3::tr (pt, en)); }
