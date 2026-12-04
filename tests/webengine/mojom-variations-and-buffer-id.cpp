#include "components/variations/variations.mojom-blink.h"
#include "components/variations/variations.mojom.h"
#include "services/video_capture/public/mojom/constants.mojom-blink.h"
#include "services/video_capture/public/mojom/constants.mojom.h"

#include <string>
#include <type_traits>

namespace ordinary = variations::mojom;
namespace renderer = variations::mojom::blink;

static_assert(std::is_same_v<ordinary::GoogleWebVisibility, renderer::GoogleWebVisibility>);
static_assert(static_cast<int>(ordinary::GoogleWebVisibility::FIRST_PARTY) == 1);
static_assert(std::is_same_v<decltype(ordinary::VariationsHeaders::headers_map),
                             base::flat_map<ordinary::GoogleWebVisibility, std::string>>);
static_assert(std::is_same_v<decltype(renderer::VariationsHeaders::headers_map),
                             WTF::HashMap<renderer::GoogleWebVisibility, WTF::String>>);
static_assert(video_capture::mojom::kInvalidBufferId == -1);
static_assert(video_capture::mojom::blink::kInvalidBufferId == -1);

bool roundTripVariationsHeaders(ordinary::VariationsHeadersPtr& source,
                                renderer::VariationsHeadersPtr& destination) {
  return renderer::VariationsHeaders::Deserialize(ordinary::VariationsHeaders::Serialize(&source), &destination);
}
