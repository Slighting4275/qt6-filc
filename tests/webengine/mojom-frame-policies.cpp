#include "third_party/blink/public/mojom/frame/frame_policy.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/frame_policy.mojom.h"
#include "third_party/blink/public/mojom/frame/frame_replication_state.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/frame_replication_state.mojom.h"
#include "third_party/blink/public/mojom/permissions_policy/policy_value.mojom-blink.h"
#include "third_party/blink/public/mojom/permissions_policy/policy_value.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::FrameReplicationState::frame_policy),
                            blink::FramePolicy>);
static_assert(std::is_same_v<decltype(renderer::FrameReplicationState::frame_policy),
                            blink::FramePolicy>);
static_assert(std::is_same_v<decltype(ordinary::FrameReplicationState::origin), url::Origin>);
static_assert(std::is_same_v<decltype(renderer::FrameReplicationState::origin),
                            scoped_refptr<const blink::SecurityOrigin>>);
static_assert(std::is_same_v<ordinary::PolicyValueType, renderer::PolicyValueType>);
static_assert(static_cast<int>(ordinary::PolicyValueDataView::Tag::kNullValue) == 0);
static_assert(static_cast<int>(ordinary::PolicyValueDataView::Tag::kEnumValue) == 3);

bool roundTripFramePolicy(blink::FramePolicy &source, blink::FramePolicy &destination)
{
    const auto bytes = ordinary::FramePolicy::Serialize(&source);
    return renderer::FramePolicy::Deserialize(bytes, &destination);
}
