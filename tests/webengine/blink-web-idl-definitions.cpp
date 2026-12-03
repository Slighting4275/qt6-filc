#include "qt_filc_web_idl_definitions.h"
#include "qt_filc_web_idl_dictionary_usage.h"
#include "qt_filc_web_idl_types.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace qt_filc::web_idl;

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

std::string read(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    require(bool(input), path);
    return {std::istreambuf_iterator<char>(input), {}};
}

AstGroup parse(std::string component, std::string filename, std::string_view source, bool testing = false)
{
    return {std::move(component), testing, {Parse(source, std::move(filename))}};
}

template<typename Action>
void rejects(Action action, std::string_view message)
{
    try {
        action();
    } catch (const std::runtime_error &error) {
        require(std::string_view(error.what()).contains(message), error.what());
        return;
    }
    throw std::runtime_error("expected error containing " + std::string(message));
}

std::vector<std::string_view> memberNames(const DefinitionGraph &graph, const Definition &definition)
{
    std::vector<std::string_view> names;
    for (auto member : definition.own_members)
        names.push_back(graph.Get(member).Name());
    return names;
}

void syntheticDefinitions()
{
    auto core = parse("core", "core.idl", R"idl(
        interface Parent {};
        interface Child : Parent { undefined method(); };
        interface mixin Extra { readonly attribute DOMString title; };
        interface mixin Chained { readonly attribute DOMString link; };
        Chained includes Extra;
        Child includes Extra;
        Child includes Chained;
        dictionary Options { long zebra; };
        namespace Cluster { readonly attribute boolean active; };
        callback Signal = undefined ();
        callback interface Listener { undefined onEvent(); };
        enum Choice { "one", "two" };
        typedef sequence<DOMString> Labels;
    )idl");
    auto modules = parse("modules", "modules.idl", R"idl(
        partial interface Child { undefined method(long count); };
        partial interface mixin Extra { const long DEFAULT_VALUE = 7; };
        partial dictionary Options { long alpha; };
        partial namespace Cluster { undefined reset(); };
    )idl", true);
    auto graph = BuildDefinitionGraph({std::move(core), std::move(modules)});
    require(graph.definitions.size() == 10, "synthetic definition count");
    const auto &child = graph.definitions.at("Child");
    require(child.kind == DefinitionKind::kInterface && child.partials.size() == 1,
            "partial interface merge");
    require(child.ancestors == std::vector<std::string>{"Parent"}, "interface inheritance");
    require(child.mixins == std::vector<std::string>{"Extra", "Chained"} &&
                graph.definitions.at("Chained").mixins == std::vector<std::string>{"Extra"},
            "direct and mixin includes");
    require(memberNames(graph, child) == std::vector<std::string_view>{
                "method", "method", "title", "DEFAULT_VALUE", "link"},
            "base, partial, and mixin member order");
    const auto &mixedMember = child.own_members.at(3);
    const auto &source = graph.groups.at(mixedMember.fragment.group);
    require(source.component == "modules" && source.for_testing &&
                graph.Get(mixedMember.fragment).Name() == "Extra",
            "partial mixin member provenance");
    require(memberNames(graph, graph.definitions.at("Options")) ==
                std::vector<std::string_view>{"alpha", "zebra"},
            "dictionary member ordering");
    require(memberNames(graph, graph.definitions.at("Cluster")) ==
                std::vector<std::string_view>{"active", "reset"},
            "partial namespace members");
    require(graph.definitions.at("Signal").kind == DefinitionKind::kCallbackFunction &&
                graph.definitions.at("Listener").kind == DefinitionKind::kCallbackInterface &&
                graph.definitions.at("Choice").kind == DefinitionKind::kEnumeration &&
                graph.definitions.at("Labels").kind == DefinitionKind::kTypedef,
            "callback, enumeration and typedef kinds");

    rejects([] {
        BuildDefinitionGraph({parse("core", "duplicate.idl", "interface Item {}; enum Item { \"x\" };")});
    }, "duplicate definition Item");
    rejects([] {
        BuildDefinitionGraph({parse("core", "missing.idl", "partial interface Item {};")});
    }, "no full definition for partial Item");
    rejects([] {
        BuildDefinitionGraph({parse("core", "mixin.idl", "interface Item {}; Item includes Unknown;")});
    }, "unknown mixin Unknown");
    rejects([] {
        BuildDefinitionGraph({parse("core", "parent.idl", "dictionary Parent {}; interface Item : Parent {};")});
    }, "unknown or incompatible parent Parent");
    rejects([] {
        BuildDefinitionGraph({parse("core", "cycle.idl", "interface A : B {}; interface B : A {};")});
    }, "inheritance cycle");
}

void syntheticTypes()
{
    auto graph = BuildDefinitionGraph({parse("core", "types.idl", R"idl(
        typedef record<USVString, sequence<Example>> Table;
        typedef (DOMString or Table)? Choice;
        [Exposed(DedicatedWorker ExperimentalExample),
         LegacyFactoryFunction=CreateExample(optional Choice value)] interface Example {
            Promise<Choice> fetch(optional [Clamp] unsigned long count = 0);
            void append(Choice... values);
            readonly attribute [AllowShared] ArrayBufferView buffer;
        };
        dictionary Options {
            required Choice mandatory;
            Choice unspecified;
        };
    )idl")});
    const auto &example = graph.definitions.at("Example");
    const auto &fetch = graph.Get(example.own_members.at(0));
    const auto promise = ResolveType(graph, example.primary, fetch);
    const auto &choice = promise.operands.at(0);
    const auto &unionType = choice.operands.at(0);
    const auto &table = unionType.operands.at(1);
    const auto &record = table.operands.at(0);
    require(promise.kind == TypeKind::kPromise && choice.kind == TypeKind::kTypedef &&
                choice.name == "Choice" && unionType.kind == TypeKind::kUnion && unionType.nullable &&
                unionType.operands.at(0).kind == TypeKind::kString && table.name == "Table" &&
                record.kind == TypeKind::kRecord && record.operands.at(0).name == "USVString",
            "nested nullable union, reference aliases and record key");
    const auto &sequence = record.operands.at(1);
    require(sequence.kind == TypeKind::kSequence && sequence.operands.at(0).kind == TypeKind::kDefinition &&
                sequence.operands.at(0).name == "Example", "forward interface type resolution");
    const auto &count = fetch.FindChild("Arguments")->children.at(0);
    const auto optional = ResolveType(graph, example.primary, count);
    require(optional.optional && !optional.variadic && optional.name == "unsigned long" &&
                optional.extended_attributes.size() == 1 &&
                optional.extended_attributes.front().Name() == "Clamp" && count.FindChild("Default"),
            "optional argument type attributes and default value");
    const auto &append = graph.Get(example.own_members.at(1));
    const auto &values = append.FindChild("Arguments")->children.at(0);
    require(ResolveType(graph, example.primary, append).kind == TypeKind::kUndefined &&
                ResolveType(graph, example.primary, values).variadic, "void and variadic argument");
    const auto buffer = ResolveType(graph, example.primary, graph.Get(example.own_members.at(2)));
    require(buffer.kind == TypeKind::kBufferSource && buffer.name == "ArrayBufferView" &&
                buffer.extended_attributes.size() == 1 &&
                buffer.extended_attributes.front().Name() == "AllowShared",
            "Blink buffer source and extended attributes");
    const auto &options = graph.definitions.at("Options");
    require(!ResolveType(graph, options.primary, graph.Get(options.own_members.at(0))).optional &&
                ResolveType(graph, options.primary, graph.Get(options.own_members.at(1))).optional,
            "required and optional dictionary member types");
    require(ValidateDefinitionTypes(graph) == 10, "factory argument is a type and exposure metadata is a realm");
    rejects([] {
        auto graph = BuildDefinitionGraph({parse("core", "unknown.idl", "typedef Missing Test;")});
        ValidateDefinitionTypes(graph);
    }, "Unresolved Web IDL type Missing");
    rejects([] {
        auto graph = BuildDefinitionGraph({parse("core", "cycle.idl", "typedef A B; typedef B A;")});
        ValidateDefinitionTypes(graph);
    }, "Recursive or excessively nested typedef");
}

void syntheticDictionaryUsage()
{
    const auto graph = BuildDefinitionGraph({parse("core", "usage.idl", R"idl(
        dictionary Parent {};
        dictionary Nested {};
        dictionary InputOnly : Parent { Nested nested; };
        dictionary CallbackResult {};
        dictionary CallbackArgument {};
        dictionary PromiseValue {};
        dictionary Shared {};
        dictionary Unused {};
        [ConvertibleToObject] dictionary Convertible {};
        typedef sequence<InputOnly> InputSequence;
        callback Receive = CallbackResult (CallbackArgument argument);
        interface Example {
            constructor(InputSequence data);
            undefined run(Convertible options, Promise<PromiseValue> pending);
            readonly attribute Shared shared;
        };
    )idl")});
    const auto usage = DetermineDictionaryUsage(graph);
    const auto check = [&](std::string_view name, bool input, bool output) {
        const auto found = usage.find(name);
        require(found != usage.end() && found->second.input == input && found->second.output == output,
                "wrong conversion direction for " + std::string(name));
    };
    check("InputOnly", true, false);
    check("Parent", true, false);
    check("Nested", true, false);
    check("CallbackResult", true, false);
    check("CallbackArgument", false, true);
    check("Convertible", true, true);
    check("PromiseValue", true, true);
    check("Shared", true, true);
    check("Unused", false, true);
}

} // namespace

int main(int argc, char **argv)
{
    try {
        require(argc >= 2, "expected GN Web IDL AST groups");
        syntheticDefinitions();
        syntheticTypes();
        syntheticDictionaryUsage();
        auto bytes = read(argv[1]);
        rejects([&] { ReadAstGroup(std::string_view(bytes).substr(0, bytes.size() - 1), argv[1]); },
                "Unexpected opcode or object layout");
        bytes += '.';
        rejects([&] { ReadAstGroup(bytes, argv[1]); }, "Trailing data");

        std::vector<AstGroup> inputs;
        for (int index = 1; index < argc; ++index)
            inputs.push_back(ReadAstGroup(read(argv[index]), argv[index]));
        const auto graph = BuildDefinitionGraph(std::move(inputs));
        size_t partials = 0;
        size_t mixins = 0;
        for (const auto &[name, definition] : graph.definitions) {
            partials += definition.partials.size();
            mixins += definition.mixins.size();
        }
        require(graph.definitions.size() >= 2000 && partials >= 100 && mixins >= 40,
                "unexpectedly small Blink definition graph");
        const auto &window = graph.definitions.at("Window");
        require(std::ranges::contains(window.mixins, "WindowOrWorkerGlobalScope") &&
                    window.partials.size() >= 20,
                "Window cross-component partials and mixins");
        const auto &element = graph.definitions.at("HTMLDivElement");
        require(!element.ancestors.empty() && element.ancestors.front() == "HTMLElement" &&
                    std::ranges::contains(element.ancestors, "Node"),
                "HTMLDivElement inheritance");
        const auto types = ValidateDefinitionTypes(graph);
        require(types >= 15000, "unexpectedly small Blink type inventory");
        const auto usage = DetermineDictionaryUsage(graph);
        const auto inputOnly = std::ranges::count_if(usage, [](const auto &entry) {
            return entry.second.input && !entry.second.output;
        });
        const auto output = std::ranges::count_if(usage, [](const auto &entry) {
            return entry.second.output;
        });
        require(inputOnly >= 500 && output >= 100 && inputOnly + output == static_cast<std::ptrdiff_t>(usage.size()),
                "unexpected Blink dictionary conversion inventory");
        require(usage.at("EventInit").input && usage.at("UIEventInit").input,
                "event constructor dictionaries must support input conversion");
        std::cout << "Verified " << graph.definitions.size() << " Blink definitions, " << partials
                  << " partial definitions, " << mixins << " mixin inclusions, and " << types
                  << " type expressions\n"
                  << "Verified " << inputOnly << " input-only and " << output
                  << " output-capable Blink dictionaries\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
