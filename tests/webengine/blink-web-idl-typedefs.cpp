#include "third_party/blink/renderer/bindings/core/v8/v8_typedefs.h"
#include "third_party/blink/renderer/bindings/modules/v8/v8_typedefs.h"
#include "third_party/blink/renderer/core/mojo/mojo_handle.h"

#include <type_traits>

static_assert(std::is_same_v<blink::V8BufferSource,
                            blink::V8UnionArrayBufferOrArrayBufferView>);
static_assert(std::is_same_v<blink::V8UnionBufferSourceOrString,
                            blink::V8UnionArrayBufferOrArrayBufferViewOrString>);
static_assert(std::is_same_v<blink::V8GPUExtent3D,
                            blink::V8UnionGPUExtent3DDictOrUnsignedLongEnforceRangeSequence>);
static_assert(std::is_same_v<blink::V8XRWebGLRenderingContext,
                            blink::V8UnionWebGL2RenderingContextOrWebGLRenderingContext>);

using WriteMessage = MojoResult (blink::MojoHandle::*)(const blink::V8BufferSource*,
                                                     const blink::HeapVector<blink::Member<blink::MojoHandle>>&);
static_assert(std::is_same_v<decltype(&blink::MojoHandle::writeMessage), WriteMessage>);
