#include "third_party/blink/renderer/core/css/properties/css_property_instances.h"
#include "third_party/blink/renderer/core/css/property_bitsets.h"

#include <type_traits>

static_assert(std::is_same_v<decltype(blink::GetCSSPropertyColor()), const blink::css_longhand::Color&>);
static_assert(std::is_same_v<decltype(blink::GetCSSPropertyMargin()), const blink::css_shorthand::Margin&>);

int main()
{
    using namespace blink;
    if (!kLogicalGroupProperties.Has(CSSPropertyID::kMarginInlineStart) ||
        !kSurrogateProperties.Has(CSSPropertyID::kMarginInlineStart) ||
        kLogicalGroupProperties.Has(CSSPropertyID::kMarginLeft))
        return 1;
    if (!kKnownExposedProperties.Has(CSSPropertyID::kColor) ||
        !kKnownExposedProperties.Has(CSSPropertyID::kAliasWebkitTransform) ||
        kKnownExposedProperties.Has(CSSPropertyID::kInternalVisitedColor) ||
        kKnownExposedProperties.Has(CSSPropertyID::kWebkitLineClamp))
        return 2;
}
