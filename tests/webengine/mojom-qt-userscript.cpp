#include "qtwebengine/userscript/userscript.mojom.h"

#include <type_traits>

using qtwebengine::mojom::UserScriptData;
static_assert(std::is_same_v<decltype(UserScriptData::scriptId), uint64_t>);
static_assert(std::is_same_v<decltype(UserScriptData::worldId), uint8_t>);

auto serializeScript(QtWebEngineCore::UserScriptData &script)
{
    return UserScriptData::SerializeAsMessage(&script);
}
