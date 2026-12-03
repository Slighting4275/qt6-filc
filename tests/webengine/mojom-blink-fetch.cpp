#include "third_party/blink/public/mojom/fetch/fetch_api_request.mojom-blink.h"
#include "third_party/blink/public/mojom/fetch/fetch_api_request.mojom.h"
#include "third_party/blink/public/mojom/fetch/fetch_api_response.mojom-blink.h"
#include "third_party/blink/public/mojom/fetch/fetch_api_response.mojom.h"
#include "third_party/blink/renderer/platform/loader/fetch/fetch_api_request_body_mojom_traits.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::FetchAPIRequest::body),
                            scoped_refptr<network::ResourceRequestBody>>);
static_assert(std::is_same_v<decltype(renderer::FetchAPIRequest::body), blink::ResourceRequestBody>);
static_assert(std::is_same_v<decltype(ordinary::FetchAPIResponse::blob), ordinary::SerializedBlobPtr>);
static_assert(std::is_same_v<decltype(renderer::FetchAPIResponse::blob),
                            scoped_refptr<blink::BlobDataHandle>>);

bool roundTripFetchBody(renderer::FetchAPIRequestPtr &source, renderer::FetchAPIRequestPtr &destination)
{
    auto message = renderer::FetchAPIRequest::SerializeAsMessage(&source);
    return renderer::FetchAPIRequest::DeserializeFromMessage(std::move(message), &destination);
}
