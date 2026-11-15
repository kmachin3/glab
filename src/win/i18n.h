// i18n.h
//
// Minimal localization: every user-visible string lives in texts.inc in each
// supported language, and tr() returns the one for the current language.
#pragma once

#include <initializer_list>
#include <string>

namespace app {

// The language the user can choose. kAuto follows the Windows display language.
enum class Language {
    kAuto,
    kEnglish,
    kSpanish,
};

// One identifier per string in texts.inc.
enum class Text {
#define GLAB_TEXT(id, english, spanish) id,
#include "texts.inc"
#undef GLAB_TEXT
};

// Selects the language used by tr(). kAuto picks Spanish if Windows is
// displayed in Spanish and English otherwise.
void setLanguage(Language language);

// The language actually in use (never kAuto).
Language activeLanguage();

// Returns the text for the active language.
const wchar_t* tr(Text id);

// Replaces {0}, {1}, ... in a pattern with the given arguments.
std::wstring format(const wchar_t* pattern, std::initializer_list<std::wstring> arguments);

// Conversions used when saving and loading the setting ("auto", "en", "es").
std::wstring languageToCode(Language language);
Language languageFromCode(const std::wstring& code);

}  // namespace app
