#include "third_party/blink/public/mojom/choosers/color_chooser.mojom-blink-forward.h"
#include "third_party/blink/public/mojom/choosers/color_chooser.mojom-blink.h"
#include "third_party/blink/public/mojom/choosers/color_chooser.mojom.h"
#include "third_party/blink/public/mojom/choosers/popup_menu.mojom-blink.h"
#include "third_party/blink/public/mojom/choosers/popup_menu.mojom.h"
#include "third_party/blink/public/mojom/window_features/window_features.mojom-blink.h"
#include "third_party/blink/public/mojom/window_features/window_features.mojom.h"

#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<ordinary::MenuItem::Type, renderer::MenuItem::Type>);
static_assert(std::is_same_v<decltype(ordinary::MenuItem::text_direction), base::i18n::TextDirection>);
static_assert(std::is_same_v<decltype(renderer::MenuItem::text_direction), base::i18n::TextDirection>);
static_assert(std::is_same_v<decltype(ordinary::WindowFeatures::bounds), gfx::Rect>);
static_assert(std::is_same_v<decltype(renderer::WindowFeatures::bounds), gfx::Rect>);
static_assert(std::is_same_v<decltype(ordinary::ColorSuggestion::color), uint32_t>);
static_assert(std::is_same_v<decltype(renderer::ColorSuggestion::color), uint32_t>);
static_assert(std::is_same_v<decltype(ordinary::ColorSuggestion::label), std::string>);
static_assert(std::is_same_v<decltype(renderer::ColorSuggestion::label), WTF::String>);
static_assert(std::is_same_v<renderer::EyeDropperChooser::ChooseCallback, base::OnceCallback<void(bool, uint32_t)>>);

void openColorChooser(renderer::ColorChooserFactory& factory,
                      mojo::PendingReceiver<renderer::ColorChooser> chooser,
                      mojo::PendingRemote<renderer::ColorChooserClient> client,
                      WTF::Vector<renderer::ColorSuggestionPtr> suggestions)
{
    factory.OpenColorChooser(std::move(chooser), std::move(client), 0xff112233, std::move(suggestions));
}

bool roundTripWindowFeatures(ordinary::WindowFeaturesPtr &source, renderer::WindowFeaturesPtr &destination)
{
    const auto bytes = ordinary::WindowFeatures::Serialize(&source);
    return renderer::WindowFeatures::Deserialize(bytes, &destination);
}
