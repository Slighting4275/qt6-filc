#include "third_party/blink/renderer/core/style/computed_style_base_constants.h"

#include <sstream>
#include <type_traits>

static_assert(std::is_same_v<std::underlying_type_t<blink::EPosition>, uint8_t>);
static_assert(static_cast<unsigned>(blink::TextDecorationLine::kNone) == 0);
static_assert(static_cast<unsigned>(blink::TextDecorationLine::kUnderline) == 1);
static_assert(static_cast<unsigned>(blink::TextDecorationLine::kOverline) == 2);
static_assert(blink::kTextDecorationLineBits == 6);

int main()
{
    using blink::EPosition;
    using blink::TextDecorationLine;
    auto lines = TextDecorationLine::kUnderline;
    lines |= TextDecorationLine::kOverline;
    if ((lines & TextDecorationLine::kLineThrough) != TextDecorationLine::kNone)
        return 1;
    std::ostringstream text;
    text << EPosition::kStatic << ' ' << lines;
    return text.str() == "static underline overline " ? 0 : 2;
}
