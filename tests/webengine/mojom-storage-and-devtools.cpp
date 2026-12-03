#include "third_party/blink/public/mojom/devtools/devtools_agent.mojom-blink.h"
#include "third_party/blink/public/mojom/devtools/devtools_agent.mojom.h"
#include "third_party/blink/public/mojom/dom_storage/storage_area.mojom-blink.h"
#include "third_party/blink/public/mojom/dom_storage/storage_area.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(ordinary::StorageArea::kPerStorageAreaQuota == 10 * 1024 * 1024);
static_assert(renderer::StorageArea::kPerStorageAreaOverQuotaAllowance == 100 * 1024);
static_assert(std::is_same_v<decltype(ordinary::KeyValue::key), std::vector<uint8_t>>);
static_assert(std::is_same_v<decltype(renderer::KeyValue::key), blink::Vector<uint8_t>>);
static_assert(std::is_same_v<decltype(ordinary::DevToolsMessage::data), mojo_base::BigBuffer>);
static_assert(std::is_same_v<decltype(renderer::DevToolsMessage::data), mojo_base::BigBuffer>);

using GetAll = bool (ordinary::StorageArea::*)(mojo::PendingRemote<ordinary::StorageAreaObserver>,
                                              std::vector<ordinary::KeyValuePtr>*);
static_assert(std::is_same_v<decltype(static_cast<GetAll>(&ordinary::StorageArea::GetAll)), GetAll>);
