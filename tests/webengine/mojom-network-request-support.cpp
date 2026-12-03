#include "services/network/public/mojom/client_security_state.mojom-blink.h"
#include "services/network/public/mojom/data_pipe_getter.mojom-blink.h"
#include "services/network/public/mojom/fetch_retry_options.mojom-blink.h"
#include "services/network/public/mojom/http_request_headers.mojom-blink.h"
#include "services/network/public/mojom/http_request_headers.mojom.h"

#include <optional>
#include <type_traits>
#include <utility>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

static_assert(std::is_same_v<decltype(renderer::ClientSecurityState::cross_origin_embedder_policy),
                            network::CrossOriginEmbedderPolicy>);
static_assert(std::is_same_v<decltype(renderer::FetchRetryOptions::backoff_factor), std::optional<double>>);

bool roundTripRequestHeaders(net::HttpRequestHeaders &source, net::HttpRequestHeaders &destination)
{
    const auto bytes = ordinary::HttpRequestHeaders::Serialize(&source);
    return renderer::HttpRequestHeaders::Deserialize(bytes, &destination);
}

void readRequestBody(renderer::DataPipeGetter &getter, mojo::ScopedDataPipeProducerHandle pipe,
                     renderer::DataPipeGetter::ReadCallback callback)
{
    getter.Read(std::move(pipe), std::move(callback));
}
