#include "cc/mojom/render_frame_metadata.mojom-blink.h"
#include "cc/mojom/render_frame_metadata.mojom.h"

#include <type_traits>

namespace ordinary = cc::mojom;
namespace renderer = cc::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::RenderFrameMetadata::selection),
                            viz::Selection<gfx::SelectionBound>>);
static_assert(std::is_same_v<decltype(renderer::RenderFrameMetadata::selection),
                            viz::Selection<gfx::SelectionBound>>);
static_assert(std::is_same_v<decltype(renderer::RenderFrameMetadata::new_vertical_scroll_direction),
                            viz::VerticalScrollDirection>);

bool roundTripFrameMetadata(cc::RenderFrameMetadata &source, cc::RenderFrameMetadata &destination)
{
    const auto bytes = ordinary::RenderFrameMetadata::Serialize(&source);
    return renderer::RenderFrameMetadata::Deserialize(bytes, &destination);
}
