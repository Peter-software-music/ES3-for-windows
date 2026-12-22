// Idioma dos textos para o usuario. Cada texto e escrito nas duas linguas no lugar em que e usado: tr ("Português", "English").
// O que esta desenhado no painel do sintetizador continua em ingles nos dois idiomas, como no original.
#pragma once

#include <atomic>
#include <string>

namespace es3
{

enum class Language { Portuguese, English };

inline std::atomic<Language>& languageSetting()
{
    static std::atomic<Language> current { Language::Portuguese };
    return current;
}
inline bool english()                                          { return languageSetting().load (std::memory_order_relaxed) == Language::English; }
inline const char* tr (const char* pt, const char* en)         { return english() ? en : pt; }

} // namespace es3
