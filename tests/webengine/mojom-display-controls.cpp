#include "cc/mojom/browser_controls_params.mojom-blink.h"
#include "cc/mojom/browser_controls_params.mojom.h"

bool roundTripBrowserControls(cc::BrowserControlsParams &source,
                              cc::BrowserControlsParams &destination)
{
    const auto bytes = cc::mojom::BrowserControlsParams::Serialize(&source);
    return cc::mojom::blink::BrowserControlsParams::Deserialize(bytes, &destination);
}
