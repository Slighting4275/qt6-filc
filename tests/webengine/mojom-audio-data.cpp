#include "media/mojo/mojom/audio_data.mojom-blink.h"
#include "media/mojo/mojom/audio_data.mojom-shared-internal.h"
#include "media/mojo/mojom/audio_data.mojom.h"

#include <cstddef>
#include <concepts>
#include <cstdint>
#include <vector>

static_assert(std::same_as<decltype(media::mojom::AudioDataS16::data), std::vector<std::int16_t>>);
static_assert(std::same_as<decltype(media::mojom::blink::AudioDataS16::data), blink::Vector<std::int16_t>>);
static_assert(std::same_as<decltype(media::mojom::AudioDataS16::frame_count), std::int32_t>);
static_assert(std::same_as<decltype(media::mojom::blink::AudioDataS16::sample_rate), std::int32_t>);

using AudioWireData = media::mojom::internal::AudioDataS16_Data;
static_assert(sizeof(AudioWireData) == 32);
static_assert(offsetof(AudioWireData, frame_count) == 16);
static_assert(offsetof(AudioWireData, data) == 24);
