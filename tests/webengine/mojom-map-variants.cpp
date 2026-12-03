#include "gpu/ipc/common/memory_stats.mojom-blink.h"
#include "gpu/ipc/common/memory_stats.mojom.h"

#include <cstddef>
#include <type_traits>

using Stats = gpu::mojom::VideoMemoryUsageStats;
using BlinkStats = gpu::mojom::blink::VideoMemoryUsageStats;
using BlinkProcess = gpu::mojom::blink::VideoMemoryProcessStatsPtr;
using NativeStats = gpu::VideoMemoryUsageStats;

static_assert(std::is_same_v<decltype(Stats::process_map),
                             base::flat_map<int32_t, NativeStats::ProcessStats>>);
static_assert(std::is_same_v<decltype(BlinkStats::process_map),
                             blink::HashMap<int32_t, BlinkProcess>>);
static_assert(sizeof(Stats::Data_) == 24);
static_assert(offsetof(Stats::Data_, process_map) == 8);
static_assert(offsetof(Stats::Data_, bytes_allocated) == 16);

void compileMapBindings(mojo::Message &message, NativeStats &ordinary,
                        gpu::mojom::blink::VideoMemoryUsageStatsPtr &blink)
{
    using namespace mojo::internal;
    using gpu::mojom::VideoMemoryUsageStatsDataView;

    MessageFragment<Stats::Data_> fragment(message);
    Serialize<VideoMemoryUsageStatsDataView>(ordinary, fragment);
    Serialize<VideoMemoryUsageStatsDataView, SendValidation::kWarning>(blink, fragment);
    Deserialize<VideoMemoryUsageStatsDataView>(fragment.data(), &ordinary, &message);
}
