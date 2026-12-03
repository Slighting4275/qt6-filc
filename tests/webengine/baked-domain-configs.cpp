#include "components/domain_reliability/baked_in_configs.h"

#include <cstddef>
#include <string_view>

int main()
{
    const auto *configs = domain_reliability::kBakedInJsonConfigs;
    bool containsAnalytics = false;
    for (std::size_t index = 0; index < 20; ++index) {
        if (!configs[index])
            return 1;
        const std::string_view config(configs[index]);
        if (!config.starts_with("{\"origin\":\"https://") || !config.ends_with('}') ||
            !config.contains("\"collectors\":["))
            return 2;
        containsAnalytics |= config.contains("\"origin\":\"https://google-analytics.com/\"");
    }
    return !containsAnalytics || configs[20] != nullptr;
}
