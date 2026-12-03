#include "third_party/blink/renderer/core/css/css_property_names.h"
#include "third_party/blink/renderer/core/css/hash_tools.h"

#include <string_view>

int main()
{
    using namespace blink;
    const auto lookup = [](std::string_view name) {
        return FindProperty(name.data(), static_cast<unsigned>(name.size()));
    };
    const auto *transform = lookup("transform");
    const auto *alias = lookup("-webkit-transform");
    const auto *visited = lookup("-internal-visited-color");
    const auto *clamp = lookup("-webkit-line-clamp");
    if (!transform || transform->id_and_exposed_bit != static_cast<int>(CSSPropertyID::kTransform) ||
        !alias || alias->id_and_exposed_bit != static_cast<int>(CSSPropertyID::kAliasWebkitTransform) ||
        ResolveCSSPropertyID(CSSPropertyID::kAliasWebkitTransform) != CSSPropertyID::kTransform)
        return 1;
    if (!visited || !(visited->id_and_exposed_bit & kNotKnownExposedPropertyBit) ||
        !clamp || !(clamp->id_and_exposed_bit & kNotKnownExposedPropertyBit) ||
        lookup("-alternative-webkit-line-clamp"))
        return 2;
    if (lookup("Transform") || lookup("transfor") || lookup({}))
        return 3;
}
