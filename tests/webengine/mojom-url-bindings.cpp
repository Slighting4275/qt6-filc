#include "url/mojom/origin.mojom-blink.h"
#include "url/mojom/origin.mojom.h"
#include "url/mojom/scheme_host_port.mojom-blink.h"
#include "url/mojom/scheme_host_port.mojom.h"
#include "url/mojom/url.mojom-blink.h"
#include "url/mojom/url.mojom.h"

#include <optional>
#include <string>
#include <type_traits>

static_assert(url::mojom::kMaxURLChars == 2 * 1024 * 1024);
static_assert(url::mojom::blink::kMaxURLChars == url::mojom::kMaxURLChars);
static_assert(std::is_same_v<decltype(url::mojom::Url::url), std::string>);
static_assert(std::is_same_v<decltype(url::mojom::blink::Url::url), blink::String>);
static_assert(std::is_same_v<decltype(url::mojom::SchemeHostPort::port), uint16_t>);
static_assert(std::is_same_v<decltype(url::mojom::blink::SchemeHostPort::host), blink::String>);
static_assert(std::is_same_v<decltype(url::mojom::Origin::nonce_if_opaque),
                             std::optional<base::UnguessableToken>>);
static_assert(std::is_same_v<decltype(url::mojom::blink::Origin::nonce_if_opaque),
                             std::optional<base::UnguessableToken>>);

void compileUrlBindings(mojo::Message &message, GURL &urlValue, blink::KURL &blinkUrl)
{
    using namespace mojo::internal;

    auto ordinary = url::mojom::Url::New("https://example.invalid/");
    auto duplicate = ordinary->Clone();
    static_cast<void>(ordinary->Equals(*duplicate));

    MessageFragment<url::mojom::internal::Url_Data> fragment(message);
    Serialize<url::mojom::UrlDataView>(urlValue, fragment);
    Serialize<url::mojom::UrlDataView, SendValidation::kWarning>(blinkUrl, fragment);
    Deserialize<url::mojom::UrlDataView>(fragment.data(), &blinkUrl, &message);
}

void compileOriginBindings(mojo::Message &message, url::Origin &origin,
                           scoped_refptr<const blink::SecurityOrigin> &blinkOrigin)
{
    using namespace mojo::internal;

    MessageFragment<url::mojom::internal::Origin_Data> fragment(message);
    Serialize<url::mojom::OriginDataView>(origin, fragment);
    Serialize<url::mojom::OriginDataView, SendValidation::kWarning>(blinkOrigin, fragment);
    Deserialize<url::mojom::OriginDataView>(fragment.data(), &blinkOrigin, &message);
}
