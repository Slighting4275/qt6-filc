#include "third_party/blink/public/common/input/web_gesture_device.h"
#include "third_party/blink/public/mojom/css/preferred_color_scheme.mojom-blink-forward.h"
#include "third_party/blink/public/mojom/css/preferred_color_scheme.mojom-blink.h"
#include "third_party/blink/public/mojom/css/preferred_contrast.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/deferred_fetch_policy.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/lifecycle.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/tree_scope_type.mojom-blink.h"
#include "third_party/blink/public/mojom/input/focus_type.mojom-blink.h"
#include "third_party/blink/public/mojom/input/gesture_event.mojom-blink.h"
#include "third_party/blink/public/mojom/input/input_event.mojom-blink.h"
#include "third_party/blink/public/mojom/messaging/delegated_capability.mojom-blink.h"
#include "third_party/blink/public/mojom/navigation/was_activated_option.mojom-blink.h"
#include "third_party/blink/public/mojom/page/page_visibility_state.mojom-blink.h"
#include "third_party/blink/public/mojom/permissions/permission_status.mojom-blink.h"
#include "third_party/blink/public/mojom/permissions_policy/document_policy_feature.mojom-blink.h"
#include "third_party/blink/public/mojom/permissions_policy/policy_disposition.mojom-blink-forward.h"
#include "third_party/blink/public/mojom/permissions_policy/policy_disposition.mojom-blink.h"
#include "third_party/blink/public/mojom/scroll/scrollbar_mode.mojom-blink.h"
#include "third_party/blink/public/mojom/security_context/insecure_request_policy.mojom-blink.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace blink_ipc = blink::mojom::blink;

static_assert(std::is_same_v<ordinary::PreferredColorScheme, blink_ipc::PreferredColorScheme>);
static_assert(std::is_same_v<ordinary::PermissionStatus, blink_ipc::PermissionStatus>);
static_assert(std::is_same_v<ordinary::PageVisibilityState, blink_ipc::PageVisibilityState>);
static_assert(std::is_same_v<ordinary::WasActivatedOption, blink_ipc::WasActivatedOption>);
static_assert(std::is_same_v<ordinary::PolicyDisposition, blink_ipc::PolicyDisposition>);
static_assert(std::is_same_v<blink::WebGestureDevice, blink_ipc::GestureDevice>);
static_assert(std::is_same_v<ordinary::EventType, blink_ipc::EventType>);
static_assert(blink_ipc::PermissionStatus::LAST == blink_ipc::PermissionStatus::ASK);
static_assert(static_cast<int>(blink_ipc::PreferredColorScheme::kDark) == 0);
static_assert(static_cast<int>(blink_ipc::PreferredContrast::kCustom) == 3);
static_assert(static_cast<int>(blink_ipc::FocusType::kPage) == 7);
static_assert(static_cast<int>(blink_ipc::ScrollbarMode::kAlwaysOff) == 1);
static_assert(static_cast<int>(blink_ipc::DocumentPolicyFeature::kForceLoadAtTop) == 3);
static_assert(static_cast<int>(blink_ipc::DocumentPolicyFeature::kIncludeJSCallStacksInCrashReports) == 14);
static_assert(static_cast<int>(blink_ipc::PolicyDisposition::kEnforce) == 0);
static_assert(static_cast<int>(blink_ipc::PolicyDisposition::kReport) == 1);
static_assert(static_cast<int>(blink_ipc::GestureDevice::kTouchscreen) == 2);
static_assert(static_cast<int>(blink_ipc::GestureDevice::kScrollbar) == 4);
static_assert(static_cast<int>(blink_ipc::InertialPhaseState::kMomentum) == 2);
static_assert(static_cast<int>(blink_ipc::EventType::kUndefined) == -1);
static_assert(blink_ipc::Button::kBarrel == blink_ipc::Button::kRight);
static_assert(static_cast<int>(blink_ipc::DeferredFetchPolicy::kDeferredFetchMinimal) == 2);
static_assert(static_cast<int>(blink_ipc::FrameLifecycleState::kFrozen) == 2);
static_assert(static_cast<int>(blink_ipc::FrameVisibility::kNotRendered) == 2);
static_assert(static_cast<int>(blink_ipc::TreeScopeType::kShadow) == 1);
static_assert(static_cast<int>(blink_ipc::DelegatedCapability::kDisplayCaptureRequest) == 3);
static_assert(static_cast<int>(blink_ipc::WasActivatedOption::kNo) == 2);
static_assert(static_cast<int>(blink_ipc::PageVisibilityState::kHiddenButPainting) == 2);

int main()
{
    if (ordinary::IsKnownEnumValue(static_cast<ordinary::DocumentPolicyFeature>(13)) ||
        !ordinary::IsKnownEnumValue(ordinary::DocumentPolicyFeature::kSyncXHR) ||
        !ordinary::IsKnownEnumValue(ordinary::InsecureRequestPolicy::kMaxInsecureRequestPolicy) ||
        ordinary::IsKnownEnumValue(static_cast<ordinary::InsecureRequestPolicy>(4)) ||
        !ordinary::IsKnownEnumValue(ordinary::PolicyDisposition::kEnforce) ||
        !ordinary::IsKnownEnumValue(ordinary::PolicyDisposition::kReport) ||
        ordinary::IsKnownEnumValue(static_cast<ordinary::PolicyDisposition>(2)) ||
        !ordinary::IsKnownEnumValue(ordinary::GestureDevice::kScrollbar) ||
        ordinary::IsKnownEnumValue(static_cast<ordinary::InertialPhaseState>(3)) ||
        !ordinary::IsKnownEnumValue(ordinary::EventType::kMouseDown) ||
        ordinary::IsKnownEnumValue(static_cast<ordinary::EventType>(-2)) ||
        ordinary::IsKnownEnumValue(static_cast<ordinary::PageVisibilityState>(3)))
        return 1;

    using Serializer = mojo::internal::Serializer<ordinary::PermissionStatus, blink_ipc::PermissionStatus>;
    int32_t wire_value = -1;
    Serializer::Serialize(blink_ipc::PermissionStatus::LAST, &wire_value);
    blink_ipc::PermissionStatus status = blink_ipc::PermissionStatus::DENIED;
    return wire_value == 2 && Serializer::Deserialize(wire_value, &status) &&
           status == blink_ipc::PermissionStatus::ASK ? 0 : 2;
}
