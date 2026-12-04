#include "dawn/wire/WireCmd_autogen.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

using namespace dawn::wire;

class Arena final : public DeserializeAllocator {
  public:
    void* GetSpace(size_t length) override {
        auto& storage = blocks_.emplace_back(std::make_unique<char[]>(std::max(length, size_t(1))));
        return storage.get();
    }

  private:
    std::vector<std::unique_ptr<char[]>> blocks_;
};

template <typename Command>
std::vector<char> Encode(const Command& command) {
    std::vector<char> bytes(command.GetRequiredSize(), static_cast<char>(0xa5));
    SerializeBuffer buffer(bytes.data(), bytes.size());
    if (command.Serialize(bytes.size(), &buffer) != WireResult::Success || buffer.AvailableSize() != 0) {
        return {};
    }
    return bytes;
}

template <typename Command>
bool Decode(const std::vector<char>& bytes, Arena& arena, Command& command) {
    if (bytes.empty()) {
        return false;
    }
    DeserializeBuffer buffer(bytes.data(), bytes.size());
    return command.Deserialize(&buffer, &arena) == WireResult::Success && buffer.AvailableSize() == 0;
}

int main() {
    Arena arena;
    BufferMapAsyncCmd map{};
    map.bufferId = 7;
    map.eventManagerHandle = {12, 5};
    map.future.id = 901;
    map.mode = WGPUMapMode_Read;
    map.offset = 32;
    map.size = 64;
    auto bytes = Encode(map);
    BufferMapAsyncCmd decoded_map{};
    if (!Decode(bytes, arena, decoded_map) || decoded_map.bufferId != map.bufferId ||
        decoded_map.eventManagerHandle.id != 12 || decoded_map.eventManagerHandle.generation != 5 ||
        decoded_map.future.id != 901 || decoded_map.mode != map.mode ||
        decoded_map.offset != map.offset || decoded_map.size != map.size) {
        return 1;
    }
    bytes.pop_back();
    if (Decode(bytes, arena, decoded_map)) {
        return 2;
    }

    ReturnBufferMapAsyncCallbackCmd callback{};
    const char message[] = {'m', 'a', 'p', 'p', 'e', 'd', '?'};
    callback.eventManager = map.eventManagerHandle;
    callback.future = map.future;
    callback.status = WGPUMapAsyncStatus_Success;
    callback.message = {message, 6};
    ReturnBufferMapAsyncCallbackCmd decoded_callback{};
    bytes = Encode(callback);
    if (!Decode(bytes, arena, decoded_callback) ||
        decoded_callback.status != WGPUMapAsyncStatus_Success ||
        std::string_view(decoded_callback.message.data, decoded_callback.message.length) != "mapped" ||
        decoded_callback.message.data == callback.message.data) {
        return 3;
    }

    auto chain = WGPU_DAWN_BUFFER_DESCRIPTOR_ERROR_INFO_FROM_WIRE_CLIENT_INIT;
    chain.outOfMemory = WGPU_TRUE;
    auto descriptor = WGPU_BUFFER_DESCRIPTOR_INIT;
    descriptor.nextInChain = &chain.chain;
    descriptor.label = {"buffer", WGPU_STRLEN};
    descriptor.usage = WGPUBufferUsage_CopySrc;
    descriptor.size = 256;
    DeviceCreateBufferCmd create{};
    create.deviceId = 3;
    create.descriptor = &descriptor;
    create.result = {17, 2};
    DeviceCreateBufferCmd decoded_create{};
    bytes = Encode(create);
    if (!Decode(bytes, arena, decoded_create) || decoded_create.deviceId != 3 ||
        decoded_create.result.generation != 2 || !decoded_create.descriptor ||
        decoded_create.descriptor->size != 256 ||
        std::string_view(decoded_create.descriptor->label.data, decoded_create.descriptor->label.length) != "buffer" ||
        !decoded_create.descriptor->nextInChain || decoded_create.descriptor->nextInChain->next != nullptr) {
        return 4;
    }
    const auto* decoded_chain = reinterpret_cast<const WGPUDawnBufferDescriptorErrorInfoFromWireClient*>(
            decoded_create.descriptor->nextInChain);
    if (decoded_chain->chain.sType != WGPUSType_DawnBufferDescriptorErrorInfoFromWireClient ||
        decoded_chain->outOfMemory != WGPU_TRUE) {
        return 5;
    }

    QueueWriteBufferCmd write{};
    const std::array<uint8_t, 4> payload{0, 0x80, 0xfe, 0xff};
    write.queueId = 13;
    write.bufferId = 17;
    write.bufferOffset = 32;
    write.size = payload.size();
    write.data = payload.data();
    QueueWriteBufferCmd decoded_write{};
    bytes = Encode(write);
    if (!Decode(bytes, arena, decoded_write) || decoded_write.queueId != 13 ||
        decoded_write.bufferId != 17 || decoded_write.bufferOffset != 32 ||
        decoded_write.size != payload.size() ||
        !std::equal(payload.begin(), payload.end(), decoded_write.data)) {
        return 6;
    }
    std::cout << "Dawn checked scalar, callback, chained descriptor, and byte array wire round trips\n";
}
