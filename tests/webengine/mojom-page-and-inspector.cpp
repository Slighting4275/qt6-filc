#include "third_party/blink/public/mojom/devtools/inspector_issue.mojom.h"
#include "third_party/blink/public/mojom/input/touch_event.mojom-blink.h"
#include "third_party/blink/public/mojom/page/page.mojom-blink.h"
#include "third_party/blink/public/mojom/page/page.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::InspectorIssueInfo::code), ordinary::InspectorIssueCode>);
static_assert(std::is_same_v<decltype(renderer::TouchEventConsumers::has_hit_testable_scrollbar), bool>);

void updatePageColors(renderer::PageBroadcast &page, const blink::ColorProviderColorMaps &colors)
{
    page.UpdateColorProviders(colors);
}

auto serializePageColors(blink::ColorProviderColorMaps &colors)
{
    return ordinary::ColorProviderColorMaps::SerializeAsMessage(&colors);
}
