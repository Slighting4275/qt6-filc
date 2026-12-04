#include "third_party/blink/public/mojom/input/input_handler.mojom-blink.h"
#include "third_party/blink/public/mojom/input/input_handler.mojom.h"
#include "third_party/blink/public/mojom/input/pointer_lock_context.mojom-blink.h"
#include "third_party/blink/public/mojom/input/stylus_writing_gesture.mojom-blink.h"
#include "third_party/blink/public/mojom/input/stylus_writing_gesture.mojom.h"
#include "ui/events/mojom/event.mojom.h"
#include "ui/events/mojom/keyboard_codes.mojom-shared.h"

#include <concepts>
#include <memory>
#include <optional>
#include <string>
#include <utility>

static_assert(static_cast<int>(ui::mojom::KeyboardCode::ALTGR) == 0xE1);
static_assert(static_cast<int>(ui::mojom::KeyboardCode::COMPOSE) == 0xE6);
static_assert(std::same_as<decltype(blink::mojom::StylusWritingGestureData::text_to_insert),
                           std::optional<std::u16string>>);
static_assert(std::same_as<decltype(blink::mojom::blink::StylusWritingGestureData::text_to_insert),
                           blink::String>);
static_assert(std::same_as<decltype(blink::mojom::StylusWritingGestureData::end_rect),
                           std::optional<gfx::Rect>>);

using PointerLock = blink::mojom::blink::PointerLockContext;
static_assert(requires(PointerLock& lock, PointerLock::RequestMouseLockChangeCallback callback) {
    lock.RequestMouseLockChange(true, std::move(callback));
});

template <typename Handler>
concept HandlesCoalescedInput = requires(Handler& handler,
                                        std::unique_ptr<blink::WebCoalescedInputEvent> event,
                                        typename Handler::DispatchEventCallback callback) {
    handler.DispatchEvent(std::move(event), std::move(callback));
    handler.DispatchNonBlockingEvent(std::move(event));
};

static_assert(HandlesCoalescedInput<blink::mojom::WidgetInputHandler>);
static_assert(HandlesCoalescedInput<blink::mojom::blink::WidgetInputHandler>);
