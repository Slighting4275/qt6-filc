#include "third_party/blink/renderer/bindings/core/v8/v8_part_init.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_union_childnodepart_documentpartroot.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_union_node_string.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_union_node_string_trustedscript.h"

#include <type_traits>
#include <utility>

using Root = blink::V8UnionChildNodePartOrDocumentPartRoot;

static_assert(std::is_same_v<decltype(std::declval<const Root&>().GetAsChildNodePart()), blink::ChildNodePart*>);
static_assert(std::is_same_v<decltype(std::declval<const Root&>().GetAsDocumentPartRoot()), blink::DocumentPartRoot*>);
static_assert(std::is_constructible_v<Root, blink::ChildNodePart*>);
static_assert(std::is_constructible_v<Root, blink::DocumentPartRoot*>);

using Node = blink::V8UnionNodeOrStringOrTrustedScript;

static_assert(std::is_same_v<decltype(std::declval<const Node&>().GetAsNode()), blink::Node*>);
static_assert(std::is_same_v<decltype(std::declval<const Node&>().GetAsTrustedScript()),
                             blink::TrustedScript*>);
static_assert(std::is_constructible_v<Node, const blink::String&>);

using NodeOrString = blink::V8UnionNodeOrString;
using Metadata = blink::Vector<blink::String>;

static_assert(std::is_constructible_v<NodeOrString, blink::Node*>);
static_assert(std::is_constructible_v<NodeOrString, const blink::String&>);
static_assert(std::is_same_v<decltype(std::declval<const blink::PartInit&>().metadata()), const Metadata&>);
static_assert(std::is_same_v<decltype(std::declval<const blink::PartInit&>().getMetadataOr(Metadata{})), Metadata>);
static_assert(requires(blink::PartInit& init, const Metadata& copy, Metadata&& move) {
    init.setMetadata(copy);
    init.setMetadata(std::move(move));
});
