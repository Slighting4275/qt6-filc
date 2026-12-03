#include "services/data_decoder/public/mojom/xml_parser.mojom-blink.h"
#include "services/data_decoder/public/mojom/xml_parser.mojom.h"
#include "services/device/public/mojom/geoposition.mojom.h"
#include "ui/accessibility/ax_constants.mojom.h"

#include <string_view>
#include <type_traits>

using data_decoder::mojom::XmlParser;
using BlinkXmlParser = data_decoder::mojom::blink::XmlParser;
static_assert(std::is_same_v<XmlParser::WhitespaceBehavior, BlinkXmlParser::WhitespaceBehavior>);
static_assert(static_cast<int>(XmlParser::WhitespaceBehavior::kPreserveSignificant) == 1);
static_assert(std::string_view(XmlParser::kTextNodeType) == "text");
static_assert(device::mojom::kBadAccuracy == -1);
static_assert(ax::mojom::kUnknownAriaColumnOrRowCount == -1);
static_assert(ax::mojom::kNoSelectionOffset == -99);
