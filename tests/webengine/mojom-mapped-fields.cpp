#include "components/content_settings/core/common/content_settings.mojom-blink.h"
#include "components/content_settings/core/common/content_settings.mojom.h"
#include "services/network/public/mojom/first_party_sets.mojom-blink.h"
#include "services/network/public/mojom/first_party_sets.mojom.h"

#include <type_traits>
#include <utility>

using NetworkSets = network::mojom::GlobalFirstPartySets;
using BrowserRule = content_settings::mojom::RuleMetaData;
using RendererRule = content_settings::mojom::blink::RuleMetaData;

static_assert(!std::is_copy_constructible_v<net::FirstPartySetsContextConfig>);
static_assert(std::is_same_v<decltype(NetworkSets::manual_config), net::FirstPartySetsContextConfig>);
static_assert(std::is_same_v<decltype(BrowserRule::last_modified), base::Time>);
static_assert(std::is_same_v<decltype(RendererRule::last_modified), base::Time>);

network::mojom::GlobalFirstPartySetsPtr makeSets(
        const base::Version &version, net::FirstPartySetsContextConfig manualConfig)
{
    return NetworkSets::New(version, decltype(NetworkSets::sets){},
                            decltype(NetworkSets::aliases){}, std::move(manualConfig));
}
