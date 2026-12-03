#include "ui/gfx/mojom/native_handle_types.mojom-blink.h"
#include "ui/gfx/mojom/native_handle_types.mojom.h"
#include "ui/gfx/mojom/presentation_feedback.mojom-blink.h"
#include "ui/gfx/mojom/presentation_feedback.mojom.h"
#include "ui/gfx/mojom/transform.mojom-blink.h"
#include "ui/gfx/mojom/transform.mojom.h"

#include <optional>
#include <type_traits>
#include <vector>

namespace {

namespace ordinary = gfx::mojom;
namespace blink_ipc = gfx::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::PresentationFeedback::display_trace_id), std::optional<int64_t>>);
static_assert(std::is_same_v<decltype(blink_ipc::PresentationFeedback::display_trace_id), std::optional<int64_t>>);
static_assert(std::is_same_v<decltype(ordinary::Transform::matrix), std::optional<std::vector<float>>>);
static_assert(std::is_same_v<decltype(blink_ipc::Transform::matrix), std::optional<blink::Vector<float>>>);
static_assert(std::is_same_v<decltype(ordinary::NativePixmapHandle::planes), std::vector<gfx::NativePixmapPlane>>);
static_assert(std::is_same_v<decltype(blink_ipc::NativePixmapHandle::planes), blink::Vector<gfx::NativePixmapPlane>>);

} // namespace
