#include <cstdint>
#include <iostream>
#include <type_traits>

#include "content/public/common/media_playback_renderer_type.mojom.h"
#include "services/network/public/mojom/integrity_algorithm.mojom-blink.h"
#include "services/network/public/mojom/integrity_algorithm.mojom.h"
#include "services/network/public/mojom/storage_access_api.mojom-blink.h"
#include "services/network/public/mojom/storage_access_api.mojom.h"
#include "ui/color/scheme_variant.mojom.h"

using color::mojom::SchemeVariant;
using content::mojom::RendererType;
using network::mojom::IntegrityAlgorithm;
using network::mojom::StorageAccessApiStatus;

static_assert(std::is_same_v<IntegrityAlgorithm, network::mojom::blink::IntegrityAlgorithm>);
static_assert(static_cast<int32_t>(IntegrityAlgorithm::kSha384) == 1);
static_assert(static_cast<int32_t>(RendererType::MOJO_RENDERER) == 1);
static_assert(static_cast<int32_t>(StorageAccessApiStatus::kAccessViaAPI) == 1);
static_assert(std::is_same_v<StorageAccessApiStatus, network::mojom::blink::StorageAccessApiStatus>);
static_assert(static_cast<int>(net::StorageAccessApiStatus::kAccessViaAPI) == 1);

int main()
{
    constexpr int32_t unknown = 100;
    if (!IsKnownEnumValue(IntegrityAlgorithm::kSha256) ||
        IsKnownEnumValue(static_cast<IntegrityAlgorithm>(unknown)) ||
        IsKnownEnumValue(static_cast<RendererType>(unknown)) ||
        IsKnownEnumValue(static_cast<StorageAccessApiStatus>(unknown)) ||
        ToKnownEnumValue(static_cast<SchemeVariant>(unknown)) != SchemeVariant::kTonalSpot) {
        return 1;
    }
    std::cout << "Mojom network, renderer, and color enums retain their wire values and validation\n";
}
