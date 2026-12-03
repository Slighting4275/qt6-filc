#include "cc/ipc/cc_param_traits_macros.h"
#include "cc/mojom/browser_controls_state.mojom-blink.h"
#include "cc/mojom/touch_action.mojom.h"
#include "ui/events/ipc/ui_events_param_traits_macros.h"
#include "ui/events/mojom/scroll_granularity.mojom-blink.h"

#include <cstdint>
#include <type_traits>

// Instantiate Chromium's IPC read and write methods without pulling in logging.
#include "ipc/param_traits_write_macros.h"
namespace IPC {
#undef CC_IPC_CC_PARAM_TRAITS_MACROS_H_
#include "cc/ipc/cc_param_traits_macros.h"
#undef UI_EVENTS_IPC_UI_EVENTS_PARAM_TRAITS_MACROS_H_
#include "ui/events/ipc/ui_events_param_traits_macros.h"
}

#include "ipc/param_traits_read_macros.h"
namespace IPC {
#undef CC_IPC_CC_PARAM_TRAITS_MACROS_H_
#include "cc/ipc/cc_param_traits_macros.h"
#undef UI_EVENTS_IPC_UI_EVENTS_PARAM_TRAITS_MACROS_H_
#include "ui/events/ipc/ui_events_param_traits_macros.h"
}

static_assert(std::is_same_v<cc::mojom::blink::BrowserControlsState, mojo::NativeEnum>);
static_assert(std::is_same_v<cc::mojom::TouchAction, mojo::NativeEnum>);
static_assert(std::is_same_v<ui::mojom::blink::ScrollGranularity, mojo::NativeEnum>);

template <typename Enum>
bool checkNativeEnum(Enum value, int32_t invalid)
{
    using Serializer = mojo::internal::Serializer<mojo::NativeEnum, Enum>;
    int32_t wire = -1;
    Serializer::Serialize(value, &wire);
    Enum decoded{};
    return wire == static_cast<int32_t>(value) &&
           Serializer::Deserialize(wire, &decoded) &&
           decoded == value &&
           !Serializer::Deserialize(invalid, &decoded);
}

int main()
{
    return checkNativeEnum(cc::BrowserControlsState::kBoth, 4) &&
           checkNativeEnum(cc::TouchAction::kMax, static_cast<int32_t>(cc::TouchAction::kMax) + 1) &&
           checkNativeEnum(ui::ScrollGranularity::kScrollByPage, 5) ? 0 : 1;
}
