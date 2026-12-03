#include "third_party/blink/public/mojom/renderer_preference_watcher.mojom-blink.h"
#include "third_party/blink/public/mojom/renderer_preferences.mojom-blink.h"
#include "third_party/blink/public/mojom/webpreferences/web_preferences.mojom-blink.h"
#include "third_party/blink/public/mojom/webpreferences/web_preferences.mojom.h"

#include <optional>
#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<ordinary::V8CacheOptions, renderer::V8CacheOptions>);
static_assert(std::is_same_v<decltype(renderer::RendererPreferences::webrtc_post_quantum_key_agreement),
                            std::optional<bool>>);
static_assert(std::is_same_v<decltype(renderer::RendererPreferences::webrtc_ip_handling_urls),
                            blink::Vector<blink::WebRtcIpHandlingUrlEntry>>);
static_assert(std::is_same_v<decltype(renderer::RendererPreferences::user_agent_override),
                            blink::UserAgentOverride>);
static_assert(std::is_same_v<decltype(renderer::RendererPreferences::selection_clipboard_buffer_available),
                            bool>);

bool roundTripWebPreferences(blink::web_pref::WebPreferences &source,
                             blink::web_pref::WebPreferences &destination)
{
    const auto bytes = ordinary::WebPreferences::Serialize(&source);
    return renderer::WebPreferences::Deserialize(bytes, &destination);
}

void updatePreferences(renderer::RendererPreferenceWatcher &watcher,
                       const blink::RendererPreferences &preferences)
{
    watcher.NotifyUpdate(preferences);
}
