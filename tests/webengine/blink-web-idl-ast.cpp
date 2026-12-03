#include "mojom-module-reader.h"

#include <iostream>

namespace {

using namespace mojom_module_test;

std::string_view nodeClass(const ModuleReader &reader, Reference node)
{
    return reader.value(node, "_cls").text;
}

Reference properties(const ModuleReader &reader, Reference node)
{
    return reader.property(node, "_properties");
}

const std::vector<Reference> &children(const ModuleReader &reader, Reference node)
{
    return reader.value(node, "_children").items;
}

Reference findChild(const ModuleReader &reader, Reference node, std::string_view type)
{
    for (const auto child : children(reader, node)) {
        if (nodeClass(reader, child) == type)
            return child;
    }
    throw std::runtime_error("Missing Web IDL AST node " + std::string(type));
}

void verifyParents(const ModuleReader &reader, Reference node)
{
    for (const auto child : children(reader, node)) {
        require(reader.property(child, "_parent") == node, "A Web IDL AST child lost its parent");
        verifyParents(reader, child);
    }
}

void verifyFixture(const ModuleReader &reader, Reference file)
{
    const auto interface = findChild(reader, file, "Interface");
    require(reader.value(properties(reader, interface), "NAME").text == "Sample",
            "Expected the Sample interface");
    const auto inherited = findChild(reader, interface, "Inherit");
    require(reader.value(properties(reader, inherited), "NAME").text == "Parent",
            "Expected interface inheritance");
    const auto exposure = findChild(reader, findChild(reader, interface, "ExtAttributes"), "ExtAttribute");
    const auto &exposed = reader.value(properties(reader, exposure), "VALUE").items;
    require(exposed.size() == 2 && reader.at(exposed.front()).text == "Window" &&
            reader.at(exposed.back()).text == "Worker", "Expected the exposure list");
    const auto constructor = findChild(reader, interface, "Constructor");
    const auto parameter = findChild(reader, findChild(reader, constructor, "Arguments"), "Argument");
    require(reader.value(properties(reader, parameter), "OPTIONAL").number == 1,
            "Expected an optional constructor argument");
    const auto defaultValue = findChild(reader, parameter, "Default");
    require(reader.value(properties(reader, defaultValue), "VALUE").text == "0",
            "Expected the original constructor default");
    const auto operation = findChild(reader, interface, "Operation");
    const auto promise = findChild(reader, findChild(reader, operation, "Type"), "Promise");
    const auto unionType = findChild(reader, findChild(reader, promise, "Type"), "UnionType");
    require(children(reader, unionType).size() == 2, "Expected two promise union members");
    const auto dictionary = findChild(reader, file, "Dictionary");
    const auto key = findChild(reader, dictionary, "Key");
    const auto typeAttributes = findChild(reader, findChild(reader, key, "Type"), "ExtAttributes");
    require(reader.value(properties(reader, findChild(reader, typeAttributes, "ExtAttribute")), "NAME").text ==
            "EnforceRange", "Expected the dictionary member's type attribute");
    require(reader.value(properties(reader, findChild(reader, file, "Includes")), "REFERENCE").text == "Extra",
            "Expected the mixin reference");
}

} // namespace

int main(int argc, char **argv)
{
    if (argc < 4 || argc > 5)
        return 2;
    try {
        const auto bytes = readFile(argv[1]);
        ModuleReader reader(bytes);
        const auto group = reader.read();
        require(reader.at(group).text == "web_idl.ast_group.AstGroup", "Expected a Blink AST group");
        const auto &component = reader.value(group, "_component");
        require(component.text == "web_idl.composition_parts.Component" && component.items.size() == 1 &&
                reader.at(component.items[0]).text == argv[2], "Expected the AST group component");
        const auto &testing = reader.value(group, "_for_testing");
        require(testing.type == Type::Boolean && (testing.number != 0) == (std::string_view(argv[3]) == "testing"),
                "Expected the AST group testing flag");
        const auto &files = reader.value(group, "_nodes").items;
        require(!files.empty(), "Expected a Web IDL file");
        for (const auto file : files) {
            require(nodeClass(reader, file) == "File" && reader.value(file, "_parent").type == Type::None &&
                    reader.value(properties(reader, file), "ERRORS").number == 0,
                    "Expected a Web IDL file root without parse errors");
            verifyParents(reader, file);
        }
        if (argc == 5) {
            require(files.size() == 1 && reader.value(properties(reader, files[0]), "NAME").text == argv[4],
                    "Expected the original Web IDL fixture path");
            verifyFixture(reader, files[0]);
        }
        std::cout << "Verified " << files.size() << " Blink Web IDL file nodes\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
