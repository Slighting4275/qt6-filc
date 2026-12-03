#include "services/device/public/mojom/hid.mojom-params-data.h"
#include "services/device/public/mojom/hid.mojom-shared.h"
#include "mojom-module-reader.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {

using namespace mojom_module_test;
using namespace device::mojom;
using namespace device::mojom::internal;

template <class View, class Data>
void verifyOldView(uint32_t size, const auto &check)
{
    std::unique_ptr<void, decltype(&std::free)> storage(std::calloc(1, size), std::free);
    require(bool(storage), "Could not allocate the old Mojo wire layout");
    auto *data = static_cast<Data *>(storage.get());
    data->header_ = {size, 0};
    check(View(data, nullptr));
}

void verifyViews()
{
    verifyOldView<HidDeviceInfoDataView, HidDeviceInfo_Data>(104, [](HidDeviceInfoDataView view) {
        mojo::ArrayDataView<uint8_t> protectedReports;
        view.GetProtectedInputReportIdsDataView(&protectedReports);
        require(protectedReports.is_null() && !view.is_excluded_by_blocklist(),
                "The version-zero HID record must default newer fields");
    });
    verifyOldView<HidManager_Connect_ParamsDataView, HidManager_Connect_Params_Data>(
            32, [](HidManager_Connect_ParamsDataView view) {
        require(!view.allow_protected_reports() && !view.allow_fido_reports(),
                "The version-zero HID request must keep both permissions false");
    });

    alignas(8) std::array<std::byte, sizeof(HidDeviceInfo_Data)> deviceBytes{};
    auto *device = reinterpret_cast<HidDeviceInfo_Data *>(deviceBytes.data());
    HidDeviceInfoDataView deviceView(device, nullptr);
    device->is_excluded_by_blocklist = true;
    device->header_ = {sizeof(*device), 1};
    require(!deviceView.is_excluded_by_blocklist(),
            "Version one must ignore the version-three flag in the same storage extent");
    device->header_.version = 3;
    require(deviceView.is_excluded_by_blocklist(), "Version three must read the blocklist flag");

    alignas(8) std::array<std::byte, sizeof(HidManager_Connect_Params_Data)> requestBytes{};
    auto *request = reinterpret_cast<HidManager_Connect_Params_Data *>(requestBytes.data());
    HidManager_Connect_ParamsDataView requestView(request, nullptr);
    request->header_ = {sizeof(*request), 1};
    request->allow_protected_reports = true;
    request->allow_fido_reports = true;
    require(requestView.allow_protected_reports() && !requestView.allow_fido_reports(),
            "Version one must read only its declared permission flag");
    request->header_.version = 2;
    require(requestView.allow_fido_reports(), "Version two must read the FIDO permission flag");
}

void verifyModule(const char *modulePath)
{
    const auto bytes = readFile(modulePath);
    ModuleReader reader(bytes);
    const auto kinds = reader.property(reader.read(), "kinds");
    const auto info = reader.property(kinds, "x:device.mojom.HidDeviceInfo");
    const auto &versions = reader.value(info, "versions").items;
    require(versions.size() == 3, "Expected three published HID record versions");
    constexpr std::array versionNumbers{0, 1, 3};
    constexpr std::array versionSizes{104, 128, 128};
    for (size_t index = 0; index < versions.size(); ++index)
        require(reader.value(versions[index], "version").number == versionNumbers[index] &&
                reader.value(versions[index], "num_bytes").number == versionSizes[index],
                "The HID record must preserve its version and size table");

    const auto manager = reader.property(kinds, "x:device.mojom.HidManager");
    const auto definition = reader.property(manager, "shared_definition");
    const auto attributes = reader.property(definition, "attributes");
    require(reader.value(manager, "version").number == 2 &&
            reader.value(attributes, "Stable").number == 1 &&
            reader.value(attributes, "Uuid").text == "9e931765-42c9-4afd-9dc5-9086621b7bb6",
            "The HID manager must preserve its interface version and UUID");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    try {
        verifyViews();
        verifyModule(argv[1]);
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
