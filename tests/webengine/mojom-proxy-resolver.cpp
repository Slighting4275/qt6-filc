#include "services/proxy_resolver/public/mojom/proxy_resolver.mojom-blink.h"
#include "services/proxy_resolver/public/mojom/proxy_resolver.mojom.h"

#include <utility>

namespace ordinary = proxy_resolver::mojom;
namespace renderer = proxy_resolver::mojom::blink;

static_assert(ordinary::ProxyResolverFactory::kServiceSandbox == sandbox::mojom::Sandbox::kService);
static_assert(renderer::ProxyResolverFactory::kServiceSandbox == sandbox::mojom::Sandbox::kService);

void createResolver(renderer::ProxyResolverFactory &factory, const blink::String &script,
                    mojo::PendingReceiver<renderer::ProxyResolver> receiver,
                    mojo::PendingRemote<renderer::ProxyResolverFactoryRequestClient> client)
{
    factory.CreateResolver(script, std::move(receiver), std::move(client));
}
