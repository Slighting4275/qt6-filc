#include "ui/base/ime/mojom/text_input_state.mojom-blink.h"
#include "ui/base/ime/mojom/text_input_state.mojom.h"
#include "ui/gfx/image/mojom/image.mojom-blink.h"
#include "ui/gfx/image/mojom/image.mojom.h"

#include <type_traits>

static_assert(std::is_same_v<decltype(ui::mojom::TextInputState::type), ui::TextInputType>);
static_assert(std::is_same_v<decltype(ui::mojom::blink::TextInputState::type), ui::TextInputType>);
static_assert(std::is_same_v<decltype(ui::mojom::blink::TextInputState::vk_policy),
                            ui::mojom::VirtualKeyboardPolicy>);
static_assert(std::is_same_v<decltype(gfx::mojom::ImageSkiaRep::bitmap), SkBitmap>);
static_assert(std::is_same_v<decltype(gfx::mojom::blink::ImageSkiaRep::bitmap), SkBitmap>);

bool roundTripImage(gfx::ImageSkia &source, gfx::ImageSkia &destination)
{
    auto message = gfx::mojom::ImageSkia::SerializeAsMessage(&source);
    return gfx::mojom::blink::ImageSkia::DeserializeFromMessage(std::move(message), &destination);
}
