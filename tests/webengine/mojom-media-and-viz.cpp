#include "components/discardable_memory/public/mojom/discardable_shared_memory_manager.mojom.h"
#include "media/midi/midi_service.mojom-blink.h"
#include "media/midi/midi_service.mojom.h"
#include "services/viz/privileged/mojom/compositing/features.mojom.h"

#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

static_assert(std::is_same_v<std::remove_cv_t<decltype(viz::mojom::EnableVizTestApis)>, base::Feature>);
static_assert(std::is_same_v<midi::mojom::PortState, midi::mojom::blink::PortState>);
static_assert(static_cast<int>(midi::mojom::Result::OK) == 1);
static_assert(std::is_same_v<decltype(midi::mojom::PortInfo::manufacturer), std::string>);
static_assert(std::is_same_v<decltype(midi::mojom::blink::PortInfo::manufacturer), WTF::String>);

void sendMidi(midi::mojom::MidiSession& session, base::TimeTicks timestamp) {
  session.SendData(0, std::vector<uint8_t>{0x90, 60, 64}, timestamp);
}

void allocateDiscardableMemory(
    discardable_memory::mojom::DiscardableSharedMemoryManager& manager,
    base::OnceCallback<void(base::UnsafeSharedMemoryRegion)> callback) {
  manager.AllocateLockedDiscardableSharedMemory(4096, 1, std::move(callback));
}
