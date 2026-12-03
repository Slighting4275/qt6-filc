#include "third_party/blink/public/mojom/blob/blob.mojom-blink.h"
#include "third_party/blink/public/mojom/blob/blob_url_store.mojom-blink.h"
#include "third_party/blink/public/mojom/blob/blob_url_store.mojom.h"
#include "third_party/blink/public/mojom/blob/data_element.mojom-blink.h"
#include "third_party/blink/public/mojom/blob/data_element.mojom.h"
#include "third_party/blink/public/mojom/blob/serialized_blob.mojom-blink.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(ordinary::DataElementBytes::kMaximumEmbeddedDataSize == 256000);
static_assert(renderer::DataElementBytes::kMaximumEmbeddedDataSize == 256000);
static_assert(std::is_invocable_v<decltype(&ordinary::BlobURLStore::ResolveAsURLLoaderFactory),
                                  ordinary::BlobURLStore &, const GURL &,
                                  mojo::PendingReceiver<network::mojom::URLLoaderFactory>>);
static_assert(std::is_invocable_v<decltype(&renderer::BlobURLStore::ResolveAsURLLoaderFactory),
                                  renderer::BlobURLStore &, const blink::KURL &,
                                  mojo::PendingReceiver<network::mojom::blink::URLLoaderFactory>>);
static_assert(std::is_invocable_v<decltype(&renderer::Blob::ReadAll), renderer::Blob &,
                                  mojo::ScopedDataPipeProducerHandle,
                                  mojo::PendingRemote<renderer::BlobReaderClient>>);

bool roundTripBlob(scoped_refptr<blink::BlobDataHandle> &source,
                   scoped_refptr<blink::BlobDataHandle> &destination)
{
    auto message = renderer::SerializedBlob::SerializeAsMessage(&source);
    return renderer::SerializedBlob::DeserializeFromMessage(std::move(message), &destination);
}
