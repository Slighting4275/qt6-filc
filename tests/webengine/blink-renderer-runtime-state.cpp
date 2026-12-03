#include "third_party/blink/public/mojom/browser_interface_broker.mojom-blink.h"
#include "third_party/blink/public/mojom/browser_interface_broker.mojom.h"
#include "third_party/blink/renderer/platform/runtime_feature_state/runtime_feature_state_override_context.h"

#include <type_traits>

namespace browser = blink::mojom;
namespace renderer = blink::mojom::blink;

using Context = blink::RuntimeFeatureStateOverrideContext;
using BrowserBroker = browser::BrowserInterfaceBroker;
using RendererBroker = renderer::BrowserInterfaceBroker;

static_assert(std::is_same_v<decltype(&BrowserBroker::GetInterface),
        void (BrowserBroker::*)(mojo::GenericPendingReceiver)>);
static_assert(std::is_same_v<decltype(&RendererBroker::GetInterface),
        void (RendererBroker::*)(mojo::GenericPendingReceiver)>);
static_assert(std::is_same_v<decltype(&Context::IsCanvasInterventionsForceDisabled),
        bool (Context::*)() const>);
static_assert(std::is_same_v<decltype(&Context::SetOriginTrialsSampleAPIBrowserReadWriteEnabled),
        bool (Context::*)(const blink::Vector<blink::String> &)>);

template<typename T>
concept HasCanvasTrialSetter = requires(T &context, const blink::Vector<blink::String> &tokens) {
    context.SetCanvasInterventionsEnabled(tokens);
};

static_assert(!HasCanvasTrialSetter<Context>);
