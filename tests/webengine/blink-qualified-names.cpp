#include "third_party/blink/renderer/core/xlink_names.h"
#include "third_party/blink/renderer/core/xml_names.h"
#include "third_party/blink/renderer/core/xmlns_names.h"

#include <type_traits>

static_assert(blink::xlink_names::kAttrsCount == 7);
static_assert(blink::xml_names::kAttrsCount == 2);
static_assert(blink::xmlns_names::kAttrsCount == 1);
static_assert(std::is_same_v<decltype(blink::xlink_names::kHrefAttr), const blink::QualifiedName&>);
static_assert(std::is_same_v<decltype(blink::xml_names::kLangAttr), const blink::QualifiedName&>);
static_assert(std::is_same_v<decltype(blink::xmlns_names::kNamespaceURI), const blink::AtomicString&>);
static_assert(std::is_same_v<decltype(blink::xml_names::GetAttrs()),
                            base::HeapArray<const blink::QualifiedName*>>);
