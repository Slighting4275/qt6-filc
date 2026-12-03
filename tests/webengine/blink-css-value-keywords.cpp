#include "third_party/blink/renderer/core/css/hash_tools.h"
#include "third_party/blink/renderer/core/css_value_keywords.h"

#include <algorithm>
#include <string>

int main()
{
    using namespace blink;
    static_assert(static_cast<int>(CSSValueID::kInherit) == 1);
    static_assert(static_cast<int>(CSSValueID::kDouble) - static_cast<int>(CSSValueID::kNone) == 9);
    for (int index = 1; index < kNumCSSValueKeywords; ++index) {
        const auto id = static_cast<CSSValueID>(index);
        const auto name = GetCSSValueName(id);
        if (name.empty() || name.size() > kMaxCSSValueKeywordLength)
            return 1;
        std::string lower(name);
        std::ranges::transform(lower, lower.begin(), [](char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        });
        const auto *found = FindValue(lower.data(), static_cast<unsigned>(lower.size()));
        if (!found || found->id != index || !IsValueAllowedInMode(id, kUASheetMode))
            return 2;
        if (name.starts_with("-internal-") &&
            (IsValueAllowedInMode(id, kHTMLStandardMode) || IsValueAllowedInMode(id, kHTMLQuirksMode)))
            return 3;
    }
    constexpr auto focusRing = CSSValueID::kWebkitFocusRingColor;
    if (IsValueAllowedInMode(focusRing, kHTMLStandardMode) ||
        !IsValueAllowedInMode(focusRing, kHTMLQuirksMode) ||
        !IsValueAllowedInMode(focusRing, kUASheetMode) ||
        GetCSSValueName(CSSValueID::kNegativeInfinity) != "-infinity" ||
        FindValue("unrecognized", 12) || FindValue(nullptr, 0))
        return 4;
}
