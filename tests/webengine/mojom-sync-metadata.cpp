#include "device/gamepad/public/mojom/gamepad.mojom-params-data.h"
#include "mojom-module-reader.h"

#include <algorithm>
#include <iostream>
#include <type_traits>

namespace {

using namespace mojom_module_test;
using namespace device::mojom::internal;

static_assert(sizeof(GamepadMonitor_GamepadStartPolling_Params_Data) == 8);
static_assert(sizeof(GamepadMonitor_GamepadStartPolling_ResponseParams_Data) == 16);
static_assert(sizeof(GamepadMonitor_GamepadStopPolling_ResponseParams_Data) == 8);
static_assert(std::is_same_v<decltype(GamepadMonitor_GamepadStartPolling_ResponseParams_Data::memory_region),
                             mojo::internal::Pointer<mojo_base::mojom::internal::ReadOnlySharedMemoryRegion_Data>>);
static_assert(std::is_same_v<decltype(GamepadMonitor_SetObserver_Params_Data::gamepad_observer),
                             mojo::internal::Interface_Data>);

Reference findMethod(const ModuleReader &reader, Reference interfaceKind, std::string_view name)
{
    const auto interface = reader.property(interfaceKind, "shared_definition");
    const auto &entries = reader.value(interface, "methods").items;
    const auto found = std::ranges::find_if(entries, [&](Reference entry) {
        return reader.value(entry, "mojom_name").text == name;
    });
    require(found != entries.end(), "A declared Mojo method is missing");
    return *found;
}

void verify(const char *gamepadPath, const char *fixturePath)
{
    const auto gamepadBytes = readFile(gamepadPath);
    ModuleReader gamepad(gamepadBytes);
    const auto gamepadKinds = gamepad.property(gamepad.read(), "kinds");
    const auto monitor = gamepad.property(gamepadKinds, "x:device.mojom.GamepadMonitor");
    const auto start = findMethod(gamepad, monitor, "GamepadStartPolling");
    const auto stop = findMethod(gamepad, monitor, "GamepadStopPolling");
    const auto observer = findMethod(gamepad, monitor, "SetObserver");
    require(gamepad.value(gamepad.property(start, "attributes"), "Sync").number == 1 &&
            gamepad.value(gamepad.property(stop, "attributes"), "Sync").number == 1 &&
            gamepad.value(observer, "attributes").type == Type::None,
            "Only the two declared GamepadMonitor methods may be synchronous");
    const auto &reply = gamepad.value(start, "response_parameters").items;
    require(reply.size() == 1 &&
            gamepad.value(gamepad.property(reply.front(), "kind"), "spec").text ==
                    "x:mojo_base.mojom.ReadOnlySharedMemoryRegion" &&
            gamepad.value(stop, "response_parameters").items.empty(),
            "The synchronous methods must preserve their reply types");

    const auto fixtureBytes = readFile(fixturePath);
    ModuleReader fixture(fixtureBytes);
    const auto fixtureKinds = fixture.property(fixture.read(), "kinds");
    const auto interface = fixture.property(fixtureKinds, "x:sync.test.SyncFixture");
    const auto disabledInterface = fixture.property(fixtureKinds, "x:sync.test.NoDebugAlias");
    const auto debugAttributes = fixture.property(fixture.property(interface, "shared_definition"), "attributes");
    const auto disabledDebugAttributes =
            fixture.property(fixture.property(disabledInterface, "shared_definition"), "attributes");
    require(fixture.value(debugAttributes, "DispatchDebugAlias").number == 1 &&
            fixture.value(disabledDebugAttributes, "DispatchDebugAlias").number == 0,
            "Interface metadata must preserve both DispatchDebugAlias values");
    const auto call = findMethod(fixture, interface, "Run");
    const auto attributes = fixture.property(call, "attributes");
    const auto unestimated = findMethod(fixture, interface, "Unestimated");
    const auto unestimatedAttributes = fixture.property(unestimated, "attributes");
    const auto disabledEstimate = fixture.value(unestimatedAttributes, "EstimateSize");
    require(fixture.value(attributes, "Sync").number == 1 &&
            fixture.value(attributes, "NoInterrupt").number == 1 &&
            fixture.value(attributes, "EstimateSize").number == 1 &&
            fixture.value(attributes, "SupportsUrgent").number == 1 &&
            fixture.value(unestimatedAttributes, "SupportsUrgent").number == 0 &&
            fixture.property(attributes, "RuntimeFeature") == fixture.property(fixtureKinds, "x:sync.test.kSync") &&
            disabledEstimate.type == Type::Boolean && disabledEstimate.number == 0,
            "The method metadata must keep NoInterrupt, EstimateSize, SupportsUrgent, and RuntimeFeature");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    try {
        verify(argv[1], argv[2]);
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
