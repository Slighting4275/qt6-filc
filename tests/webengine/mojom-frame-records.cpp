#include "services/network/public/mojom/content_security_policy.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/frame_owner_properties.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/frame_owner_properties.mojom.h"
#include "third_party/blink/public/mojom/frame/policy_container.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/policy_container.mojom.h"
#include "third_party/blink/public/mojom/frame/viewport_intersection_state.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/viewport_intersection_state.mojom.h"

#include <type_traits>
#include <utility>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::FrameOwnerProperties::name), std::string>);
static_assert(std::is_same_v<decltype(renderer::FrameOwnerProperties::name), blink::String>);
static_assert(std::is_same_v<decltype(ordinary::ViewportIntersectionState::main_frame_transform),
                            gfx::Transform>);
static_assert(std::is_same_v<decltype(renderer::ViewportIntersectionState::main_frame_transform),
                            gfx::Transform>);
static_assert(std::is_same_v<decltype(ordinary::PolicyContainer::remote),
                            mojo::PendingAssociatedRemote<ordinary::PolicyContainerHost>>);
static_assert(std::is_same_v<decltype(renderer::PolicyContainerBindParams::receiver),
                            mojo::PendingAssociatedReceiver<renderer::PolicyContainerHost>>);
static_assert(std::is_same_v<decltype(renderer::PolicyContainerPolicies::cross_origin_embedder_policy),
                            network::CrossOriginEmbedderPolicy>);

void updatePolicy(renderer::PolicyContainerHost &host,
                  blink::Vector<network::mojom::blink::ContentSecurityPolicyPtr> policies)
{
    host.SetReferrerPolicy(network::mojom::ReferrerPolicy::kNever);
    host.AddContentSecurityPolicies(std::move(policies));
}
