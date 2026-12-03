#include "media/mojo/mojom/speech_recognition_recognition_context.mojom-blink.h"
#include "media/mojo/mojom/speech_recognition_recognition_context.mojom.h"
#include "services/network/public/mojom/schemeful_site.mojom-blink.h"
#include "services/network/public/mojom/schemeful_site.mojom.h"
#include "services/viz/public/mojom/compositing/surface_range.mojom-blink.h"
#include "services/viz/public/mojom/compositing/surface_range.mojom.h"

#include <optional>
#include <type_traits>
#include <vector>

static_assert(std::is_same_v<
              decltype(media::mojom::SpeechRecognitionRecognitionContext::phrases),
              std::vector<media::SpeechRecognitionPhrase>>);
static_assert(std::is_same_v<
              decltype(media::mojom::blink::SpeechRecognitionRecognitionContext::phrases),
              blink::Vector<media::mojom::blink::SpeechRecognitionPhrasePtr>>);
static_assert(std::is_same_v<decltype(network::mojom::SchemefulSite::site_as_origin),
                             url::Origin>);
static_assert(std::is_same_v<decltype(network::mojom::blink::SchemefulSite::site_as_origin),
                             scoped_refptr<const blink::SecurityOrigin>>);
static_assert(std::is_same_v<decltype(viz::mojom::SurfaceRange::start),
                             std::optional<viz::SurfaceId>>);
static_assert(std::is_same_v<decltype(viz::mojom::blink::SurfaceRange::start),
                             std::optional<viz::SurfaceId>>);

void compileRecordArray(
        mojo::Message &message, media::SpeechRecognitionRecognitionContext &ordinary,
        media::mojom::blink::SpeechRecognitionRecognitionContextPtr &blink)
{
    using namespace media::mojom;
    using namespace mojo::internal;

    MessageFragment<media::mojom::internal::SpeechRecognitionRecognitionContext_Data> fragment(message);
    Serialize<SpeechRecognitionRecognitionContextDataView>(ordinary, fragment);
    Serialize<SpeechRecognitionRecognitionContextDataView, SendValidation::kWarning>(blink, fragment);
    Deserialize<SpeechRecognitionRecognitionContextDataView>(fragment.data(), &ordinary, &message);
}
