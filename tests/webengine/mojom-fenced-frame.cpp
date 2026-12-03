#include "third_party/blink/public/mojom/fenced_frame/fenced_frame.mojom-blink.h"
#include "third_party/blink/public/mojom/fenced_frame/fenced_frame.mojom.h"
#include "third_party/blink/public/mojom/fenced_frame/fenced_frame_config.mojom-blink.h"
#include "third_party/blink/public/mojom/fenced_frame/fenced_frame_config.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

using MappedURL = blink::FencedFrame::RedactedFencedFrameProperty<GURL>;
using MappedNestedConfigs = blink::FencedFrame::RedactedFencedFrameProperty<
    std::vector<blink::FencedFrame::RedactedFencedFrameConfig>>;

static_assert(std::is_same_v<decltype(ordinary::FencedFrameConfig::mapped_url),
                            std::optional<MappedURL>>);
static_assert(std::is_same_v<decltype(renderer::FencedFrameConfig::nested_configs),
                            std::optional<MappedNestedConfigs>>);
static_assert(ordinary::PotentiallyOpaqueURLDataView::Tag::kTransparent !=
              ordinary::PotentiallyOpaqueURLDataView::Tag::kOpaque);

void applyContainerPolicy(ordinary::FencedFrameOwnerHost &host, const blink::FramePolicy &policy)
{
    host.DidChangeFramePolicy(policy);
}

auto serializeConfig(blink::FencedFrame::RedactedFencedFrameConfig &config)
{
    return ordinary::FencedFrameConfig::SerializeAsMessage(&config);
}
