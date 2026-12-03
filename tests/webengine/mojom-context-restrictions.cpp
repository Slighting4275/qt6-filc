#include "mojom-module-reader.h"

int main(int argc, char **argv)
{
    if (argc != 4)
        return 1;

    const auto contextBytes = mojom_module_test::readFile(argv[1]);
    mojom_module_test::ModuleReader context(contextBytes);
    const auto root = context.read();
    const auto kinds = context.property(root, "kinds");
    const auto values = context.property(root, "values");
    const auto browser = context.property(values, "example.context.Level.kBrowser");
    const auto restricted = context.property(kinds, "x:example.mojom.Restricted");
    const auto restriction = context.property(context.property(restricted, "shared_definition"), "attributes");
    const auto handoff = context.property(kinds, "x:example.mojom.Handoff");
    const auto &methods = context.value(context.property(handoff, "shared_definition"), "methods").items;
    if (methods.size() != 1 || context.property(restriction, "RequireContext") != browser ||
            context.property(context.property(methods.front(), "attributes"), "AllowedContext") != browser ||
            context.value(context.property(browser, "field"), "numeric_value").number != 0) {
        return 2;
    }

    const auto setBytes = mojom_module_test::readFile(argv[2]);
    mojom_module_test::ModuleReader sets(setBytes);
    const auto setsRoot = sets.read();
    const auto setKinds = sets.property(setsRoot, "kinds");
    const auto record = sets.property(setKinds, "x:network.mojom.SchemefulSite");
    const auto map = sets.property(setKinds, "m[x:network.mojom.SchemefulSite][i64]");
    if (sets.property(sets.property(map, "shared_definition"), "key_kind") != record)
        return 3;

    const auto cookieBytes = mojom_module_test::readFile(argv[3]);
    mojom_module_test::ModuleReader cookies(cookieBytes);
    const auto cookiesRoot = cookies.read();
    const auto cookieKinds = cookies.property(cookiesRoot, "kinds");
    const auto cookieValues = cookies.property(cookiesRoot, "values");
    const auto manager = cookies.property(cookieKinds, "x:network.mojom.CookieManager");
    const auto managerDefinition = cookies.property(manager, "shared_definition");
    const auto cookieBrowser = cookies.property(cookieValues, "sandbox.mojom.Context.kBrowser");
    const auto managerAttributes = cookies.property(managerDefinition, "attributes");
    return cookies.property(managerAttributes, "RequireContext") == cookieBrowser ? 0 : 4;
}
