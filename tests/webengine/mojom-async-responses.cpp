#include "mojo/public/cpp/bindings/remote.h"
#include "services/device/public/mojom/vibration_manager.mojom.h"
#include "third_party/blink/public/mojom/content_extraction/inner_html.mojom-blink.h"
#include "third_party/blink/public/mojom/content_extraction/inner_html.mojom.h"

#include <string>
#include <type_traits>
#include <utility>

using Vibration = device::mojom::VibrationManager;
using Html = blink::mojom::InnerHtmlAgent;
using BlinkHtml = blink::mojom::blink::InnerHtmlAgent;

static_assert(std::is_same_v<Vibration::VibrateCallback, base::OnceCallback<void()>>);
static_assert(std::is_same_v<Html::GetInnerHtmlCallback, base::OnceCallback<void(const std::string &)>>);
static_assert(std::is_same_v<BlinkHtml::GetInnerHtmlCallback, base::OnceCallback<void(const blink::String &)>>);
static_assert(!std::is_same_v<Vibration::ResponseValidator_, mojo::PassThroughFilter>);

void compileVibrationCallback(mojo::Remote<Vibration> &device, Vibration::VibrateCallback finished)
{
    device->Vibrate(1, std::move(finished));
}

void compileHtmlCallback(mojo::Remote<Html> &agent, Html::GetInnerHtmlCallback received)
{
    agent->GetInnerHtml(std::move(received));
}
