#include "third_party/search_engines_data/resources/definitions/prepopulated_engines.h"
#include "third_party/search_engines_data/resources/definitions/regional_settings.h"

#include <string_view>

int main()
{
    using namespace TemplateURLPrepopulateData;
    if (kAllEngines.empty() || kAllEngines.front() != &baidu ||
        std::u16string_view(baidu.name) != u"百度" || std::string_view(baidu.encoding) != "UTF-8" ||
        baidu.alternate_urls.size() != 3 || baidu.id != 21 || bing.id != 3)
        return 1;
    if (bing.regulatory_extensions.size() != 2)
        return 2;
    const auto &android = bing.regulatory_extensions.data()[1];
    if (android.variant != RegulatoryExtensionType::kAndroidEEA ||
        std::string_view(android.search_params) != "PC=U534&FORM=U534DF")
        return 2;
    const auto andorra = kRegionalSettings.find(country_codes::CountryId("AD"));
    const auto spain = kRegionalSettings.find(country_codes::CountryId("ES"));
    const auto unitedStates = kRegionalSettings.find(country_codes::CountryId("US"));
    if (andorra == kRegionalSettings.end() || spain == kRegionalSettings.end() ||
        unitedStates == kRegionalSettings.end() || andorra->second != spain->second)
        return 3;
    const auto engines = unitedStates->second->search_engines;
    if (engines.empty() || *engines.data() != &google)
        return 3;
}
