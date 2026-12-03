#include "third_party/blink/renderer/bindings/core/v8/v8_event_init.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_ui_event_init.h"

#include <cstdint>
#include <type_traits>
#include <utility>

static_assert(std::is_base_of_v<blink::bindings::DictionaryBase, blink::EventInit>);
static_assert(std::is_base_of_v<blink::EventInit, blink::UIEventInit>);
static_assert(std::is_same_v<decltype(std::declval<const blink::UIEventInit&>().view()), blink::DOMWindow*>);
static_assert(std::is_same_v<decltype(std::declval<const blink::UIEventInit&>().sourceCapabilities()),
                            blink::InputDeviceCapabilities*>);
static_assert(std::is_same_v<decltype(std::declval<const blink::UIEventInit&>().detail()), int32_t>);

void setEventDefaults(blink::UIEventInit &event)
{
    event.setBubbles(false);
    event.setCancelable(false);
    event.setComposed(false);
    event.setDetail(0);
    event.setSourceCapabilities(nullptr);
    event.setView(nullptr);
}
