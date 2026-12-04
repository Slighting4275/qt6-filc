#include "third_party/blink/renderer/core/css/css_value_id_mappings.h"

int main() {
  using namespace blink;
  if (CssValueIDToPlatformEnum<EPosition>(CSSValueID::kSticky) != EPosition::kSticky ||
      PlatformEnumToCSSValueID(EPosition::kRelative) != CSSValueID::kRelative ||
      CssValueIDToPlatformEnum<EBoxOrient>(CSSValueID::kVertical) != EBoxOrient::kVertical ||
      PlatformEnumToCSSValueID(EBoxOrient::kHorizontal) != CSSValueID::kHorizontal) {
    return 1;
  }
  if (CssValueIDToPlatformEnum<UnicodeBidi>(CSSValueID::kBidiOverride) !=
          UnicodeBidi::kBidiOverride ||
      PlatformEnumToCSSValueID(UnicodeBidi::kIsolateOverride) != CSSValueID::kIsolateOverride ||
      CssValueIDToPlatformEnum<UnicodeBidi>(CSSValueID::kWebkitIsolate) != UnicodeBidi::kIsolate) {
    return 2;
  }
  if (CssValueIDToPlatformEnum<TextDecorationLine>(CSSValueID::kNone) !=
          TextDecorationLine::kNone ||
      CssValueIDToPlatformEnum<TextDecorationLine>(CSSValueID::kLineThrough) !=
          TextDecorationLine::kLineThrough ||
      detail::platformEnumToCSSValueIDGenerated(TextDecorationLine::kGrammarError) !=
          CSSValueID::kGrammarError) {
    return 3;
  }
  return 0;
}
