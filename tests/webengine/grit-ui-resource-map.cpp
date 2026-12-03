#include "grit/ui_resources.h"
#include "grit/ui_resources_map.h"

#include <cassert>
#include <set>
#include <string_view>

int main()
{
    static_assert(IDR_FOLDER_CLOSED == 47528);
    static_assert(IDR_FOLDER_OPEN == IDR_FOLDER_CLOSED + 2);
#ifdef IDR_FOLDER_CLOSED_WHITE
#error Linux must reserve the ID for the Apple variant without publishing it.
#endif

    std::set<std::string_view> names;
    std::set<int> ids;
    for (const auto &resource : kUiResources) {
        const std::string_view name = resource.path;
        assert(name.starts_with("IDR_"));
        assert(!resource.filepath);
        assert(names.insert(name).second && ids.insert(resource.id).second);
        if (name == "IDR_FOLDER_OPEN")
            assert(resource.id == IDR_FOLDER_OPEN);
        if (name == "IDR_FOLDER_CLOSED")
            assert(resource.id == IDR_FOLDER_CLOSED);
    }
    assert(names.contains("IDR_FOLDER_CLOSED") && names.contains("IDR_FOLDER_OPEN"));
    assert(!names.contains("IDR_FOLDER_CLOSED_WHITE") && !ids.contains(47529));
}
