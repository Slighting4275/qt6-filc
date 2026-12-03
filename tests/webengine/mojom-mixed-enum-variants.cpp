#include "ui/base/mojom/window_open_disposition.mojom-blink.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/gl/mojom/gl_implementation.mojom-blink.h"
#include "ui/gl/mojom/gl_implementation.mojom.h"

#include <type_traits>

static_assert(std::is_same_v<decltype(gl::mojom::GLImplementationParts::gl), gl::GLImplementation>);
static_assert(std::is_same_v<decltype(gl::mojom::GLImplementationParts::angle), gl::mojom::ANGLEImplementation>);
static_assert(std::is_same_v<gl::mojom::blink::ANGLEImplementation, gl::mojom::ANGLEImplementation>);
static_assert(std::is_same_v<decltype(ui::mojom::ClickModifiers::ctrl_key), bool>);
static_assert(std::is_same_v<ui::mojom::blink::WindowOpenDisposition, ui::mojom::WindowOpenDisposition>);

void compileGlEnumBindings(mojo::Message &message, gl::GLImplementationParts &native,
                           gl::mojom::GLImplementationPartsPtr &ordinary,
                           gl::mojom::blink::GLImplementationPartsPtr &blink)
{
    using namespace mojo::internal;
    using gl::mojom::GLImplementationPartsDataView;

    MessageFragment<gl::mojom::internal::GLImplementationParts_Data> fragment(message);
    Serialize<GLImplementationPartsDataView>(native, fragment);
    Serialize<GLImplementationPartsDataView, SendValidation::kWarning>(ordinary, fragment);
    Serialize<GLImplementationPartsDataView, SendValidation::kWarning>(blink, fragment);
    Deserialize<GLImplementationPartsDataView>(fragment.data(), &ordinary, &message);
}
