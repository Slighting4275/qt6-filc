#include "third_party/blink/public/mojom/device_posture/device_posture_provider.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/frame_visual_properties.mojom-blink.h"
#include "third_party/blink/public/mojom/widget/device_emulation_params.mojom-blink.h"
#include "third_party/blink/public/mojom/widget/visual_properties.mojom-blink.h"
#include "third_party/blink/public/mojom/widget/visual_properties.mojom.h"

#include <optional>
#include <type_traits>
#include <utility>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(renderer::FrameVisualProperties::screen_infos),
                            display::ScreenInfos>);
static_assert(std::is_same_v<decltype(renderer::VisualProperties::browser_controls_params),
                            cc::BrowserControlsParams>);
static_assert(std::is_same_v<decltype(renderer::VisualProperties::local_surface_id),
                            std::optional<viz::LocalSurfaceId>>);
static_assert(std::is_same_v<decltype(renderer::DeviceEmulationParams::view_position),
                            std::optional<gfx::Point>>);
static_assert(static_cast<int>(renderer::DevicePostureType::kFolded) == 1);

bool roundTripVisualProperties(blink::VisualProperties &source,
                               blink::VisualProperties &destination)
{
    const auto bytes = ordinary::VisualProperties::Serialize(&source);
    return renderer::VisualProperties::Deserialize(bytes, &destination);
}

void observePosture(renderer::DevicePostureProvider &provider,
                    mojo::PendingRemote<renderer::DevicePostureClient> client,
                    renderer::DevicePostureProvider::AddListenerAndGetCurrentPostureCallback callback)
{
    provider.AddListenerAndGetCurrentPosture(std::move(client), std::move(callback));
}
