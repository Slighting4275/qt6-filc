#include "third_party/blink/public/mojom/page_state/page_state.mojom-blink.h"
#include "third_party/blink/public/mojom/page_state/page_state.mojom.h"
#include "third_party/blink/public/mojom/permissions/permission.mojom-blink-forward.h"
#include "third_party/blink/public/mojom/permissions/permission.mojom-blink.h"
#include "third_party/blink/public/mojom/permissions/permission.mojom.h"

#include <type_traits>
#include <utility>
#include <vector>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<ordinary::EmbeddedPermissionControlResult, renderer::EmbeddedPermissionControlResult>);
static_assert(static_cast<int>(renderer::EmbeddedPermissionControlResult::kDenied) == 2);
static_assert(std::is_same_v<decltype(ordinary::EmbeddedPermissionRequestDescriptor::element_position), gfx::Rect>);
static_assert(std::is_same_v<decltype(renderer::EmbeddedPermissionRequestDescriptor::element_position), gfx::Rect>);
static_assert(std::is_same_v<decltype(renderer::PermissionDescriptor::extension), renderer::PermissionDescriptorExtensionPtr>);
static_assert(std::is_same_v<decltype(ordinary::FrameState::children), std::vector<ordinary::FrameStatePtr>>);
static_assert(std::is_same_v<decltype(renderer::FrameState::children), WTF::Vector<renderer::FrameStatePtr>>);
static_assert(std::is_same_v<decltype(renderer::FrameState::initiator_base_url_string), WTF::String>);
static_assert(std::is_same_v<ordinary::ScrollRestorationType, renderer::ScrollRestorationType>);
static_assert(static_cast<int>(renderer::ScrollRestorationType::kManual) == 1);

void observePermission(renderer::PermissionService& service, renderer::PermissionDescriptorPtr descriptor,
                       mojo::PendingRemote<renderer::PermissionObserver> observer) {
  service.AddPermissionObserver(std::move(descriptor), renderer::PermissionStatus::ASK, std::move(observer));
}

bool roundTripPageState(ordinary::PageStatePtr& source, renderer::PageStatePtr& destination) {
  return renderer::PageState::Deserialize(ordinary::PageState::Serialize(&source), &destination);
}
