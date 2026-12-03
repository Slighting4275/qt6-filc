#include "ui/gfx/geometry/mojom/geometry.mojom.h"
#include "ui/gfx/geometry/mojom/geometry.mojom-blink.h"

#include <type_traits>

static_assert(std::is_same_v<gfx::mojom::PointPtr, mojo::InlinedStructPtr<gfx::mojom::Point>>);
static_assert(std::is_same_v<gfx::mojom::blink::QuadFPtr, mojo::StructPtr<gfx::mojom::blink::QuadF>>);
static_assert(std::is_same_v<gfx::mojom::QuadF::DataView, gfx::mojom::blink::QuadF::DataView>);

template <typename Point, typename Quad>
bool verifyWrappers()
{
    auto point = Point::New(12, 34);
    auto copy = point->Clone();
    if (!copy->Equals(*point) || copy->x != 12 || copy->y != 34)
        return false;
    copy->y = 35;
    if (!(*point < *copy))
        return false;

    const gfx::PointF first(1.25f, 2.5f);
    const gfx::PointF second(3.75f, 4.5f);
    auto quad = Quad::New(first, second, first, second);
    auto quadCopy = quad->Clone();
    return quadCopy->Equals(*quad) && quadCopy->p2 == second && quadCopy->p3 == first;
}

template <typename Quad>
bool verifySerialization(mojo::StructPtr<Quad>& quad, mojo::StructPtr<Quad>* result)
{
    using mojo::internal::SendValidation;
    auto bytes = Quad::template Serialize<SendValidation::kFatal>(&quad);
    return Quad::Deserialize(base::span(bytes.data(), bytes.size()), result);
}

template bool verifySerialization<gfx::mojom::QuadF>(gfx::mojom::QuadFPtr&, gfx::mojom::QuadFPtr*);
template bool verifySerialization<gfx::mojom::blink::QuadF>(gfx::mojom::blink::QuadFPtr&,
                                                          gfx::mojom::blink::QuadFPtr*);

int main()
{
    return !(verifyWrappers<gfx::mojom::Point, gfx::mojom::QuadF>()
             && verifyWrappers<gfx::mojom::blink::Point, gfx::mojom::blink::QuadF>());
}
