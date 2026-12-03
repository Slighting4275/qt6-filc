#include "third_party/blink/public/mojom/choosers/popup_menu.mojom-blink.h"
#include "third_party/blink/public/mojom/choosers/popup_menu.mojom.h"
#include "third_party/blink/public/mojom/window_features/window_features.mojom-blink.h"
#include "third_party/blink/public/mojom/window_features/window_features.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<ordinary::MenuItem::Type, renderer::MenuItem::Type>);
static_assert(std::is_same_v<decltype(ordinary::MenuItem::text_direction), base::i18n::TextDirection>);
static_assert(std::is_same_v<decltype(renderer::MenuItem::text_direction), base::i18n::TextDirection>);
static_assert(std::is_same_v<decltype(ordinary::WindowFeatures::bounds), gfx::Rect>);
static_assert(std::is_same_v<decltype(renderer::WindowFeatures::bounds), gfx::Rect>);

bool roundTripWindowFeatures(ordinary::WindowFeaturesPtr &source, renderer::WindowFeaturesPtr &destination)
{
    const auto bytes = ordinary::WindowFeatures::Serialize(&source);
    return renderer::WindowFeatures::Deserialize(bytes, &destination);
}
