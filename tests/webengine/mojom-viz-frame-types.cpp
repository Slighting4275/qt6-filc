#include "services/viz/public/mojom/compositing/frame_timing_details.mojom-blink.h"
#include "services/viz/public/mojom/compositing/returned_resource.mojom-blink.h"
#include "services/viz/public/mojom/compositing/thread.mojom-shared.h"
#include "services/viz/public/mojom/hit_test/input_target_client.mojom.h"

#include <concepts>
#include <cstdint>
#include <utility>

static_assert(std::same_as<decltype(std::declval<viz::mojom::ThreadDataView>().id()), std::uint32_t>);
static_assert(static_cast<int>(viz::mojom::ThreadType::kCompositor) == 2);

using InputTarget = viz::mojom::InputTargetClient;
static_assert(requires(InputTarget& receiver, const gfx::PointF& point,
                       InputTarget::FrameSinkIdAtCallback callback) {
    receiver.FrameSinkIdAt(point, std::uint64_t{42}, std::move(callback));
});
