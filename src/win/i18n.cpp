// i18n.cpp
#include "i18n.h"

#include <windows.h>

namespace app {
namespace {

// The two string tables, built from the same list so they always line up
// with the Text enum.
const wchar_t* const kEnglishTexts[] = {
#define GLAB_TEXT(id, english, spanish) english,
#include "texts.inc"
#undef GLAB_TEXT
};

const wchar_t* const kSpanishTexts[] = {
#define GLAB_TEXT(id, english, spanish) spanish,
#include "texts.inc"
#undef GLAB_TEXT
};

// The language in use right now.
Language gActiveLanguage = Language::kEnglish;

// Picks a language from the Windows display language.
Language detectSystemLanguage() {
    const LANGID languageId = GetUserDefaultUILanguage();
    return PRIMARYLANGID(languageId) == LANG_SPANISH ? Language::kSpanish : Language::kEnglish;
}

}  // namespace

void setLanguage(Language language) {
    gActiveLanguage = (language == Language::kAuto) ? detectSystemLanguage() : language;
}

Language activeLanguage() { return gActiveLanguage; }

const wchar_t* tr(Text id) {
    const int index = static_cast<int>(id);
    return gActiveLanguage == Language::kSpanish ? kSpanishTexts[index] : kEnglishTexts[index];
}

std::wstring format(const wchar_t* pattern, std::initializer_list<std::wstring> arguments) {
    std::wstring result;
    const std::wstring text = pattern;
    for (size_t i = 0; i < text.size(); ++i) {
        // A placeholder is '{', one or more digits and '}'.
        if (text[i] == L'{') {
            size_t end = i + 1;
            size_t index = 0;
            while (end < text.size() && text[end] >= L'0' && text[end] <= L'9') {
                index = index * 10 + static_cast<size_t>(text[end] - L'0');
                ++end;
            }
            if (end > i + 1 && end < text.size() && text[end] == L'}') {
                if (index < arguments.size()) result += *(arguments.begin() + index);
                i = end;
                continue;
            }
        }
        result += text[i];
    }
    return result;
}

std::wstring languageToCode(Language language) {
    switch (language) {
        case Language::kEnglish:
            return L"en";
        case Language::kSpanish:
            return L"es";
        case Language::kAuto:
            break;
    }
    return L"auto";
}

Language languageFromCode(const std::wstring& code) {
    if (code == L"en") return Language::kEnglish;
    if (code == L"es") return Language::kSpanish;
    return Language::kAuto;
}

}  // namespace app
