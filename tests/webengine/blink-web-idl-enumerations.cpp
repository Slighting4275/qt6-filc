#include "third_party/blink/renderer/bindings/core/v8/v8_internal_enum.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_referrer_policy.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_request_mode.h"
#include "third_party/blink/renderer/bindings/modules/v8/v8_gpu_texture_format.h"

#include <string_view>

int main()
{
    using blink::V8GPUTextureFormat;
    using blink::V8InternalEnum;
    using blink::V8ReferrerPolicy;
    using blink::V8RequestMode;

    const V8RequestMode mode(V8RequestMode::Enum::kSameOrigin);
    const V8RequestMode copy(mode);
    const V8GPUTextureFormat texture(V8GPUTextureFormat::Enum::kR8Unorm);
    const V8InternalEnum test(V8InternalEnum::Enum::kBaz);
    const V8ReferrerPolicy empty(V8ReferrerPolicy::Enum::k);
    return mode == V8RequestMode::Enum::kSameOrigin &&
           std::string_view(mode.AsCStr()) == "same-origin" &&
           mode.AsCStr() == copy.AsCStr() &&
           std::string_view(texture.AsCStr()) == "r8unorm" &&
           std::string_view(test.AsCStr()) == "baz" && !empty.IsEmpty() &&
           std::string_view(empty.AsCStr()).empty() ? 0 : 1;
}
