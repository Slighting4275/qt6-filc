#include "example/inbox.mojom-blink.h"
#include "example/inbox.mojom.h"

#include <type_traits>

namespace consumerVariant = consumer::mojom;
namespace rendererVariant = consumer::mojom::blink;

using OrdinaryRecord = records::mojom::RecordPtr;
using RendererRecord = records::mojom::blink::RecordPtr;

static_assert(std::is_same_v<decltype(consumerVariant::State::item), OrdinaryRecord>);
static_assert(std::is_same_v<decltype(rendererVariant::State::item), RendererRecord>);
static_assert(std::is_same_v<decltype(consumerVariant::State::items), std::vector<OrdinaryRecord>>);
static_assert(std::is_same_v<decltype(rendererVariant::State::items), blink::Vector<RendererRecord>>);
static_assert(std::is_same_v<decltype(&consumerVariant::Inbox::Push),
        void (consumerVariant::Inbox::*)(OrdinaryRecord)>);
static_assert(std::is_same_v<decltype(&rendererVariant::Inbox::Push),
        void (rendererVariant::Inbox::*)(RendererRecord)>);
