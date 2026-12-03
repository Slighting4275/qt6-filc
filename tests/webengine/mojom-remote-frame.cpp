#include "third_party/blink/public/mojom/frame/remote_frame.mojom-blink.h"
#include "third_party/blink/public/mojom/frame/remote_frame.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::RemoteFrameInterfacesFromBrowser::frame_receiver),
                            mojo::PendingAssociatedReceiver<ordinary::RemoteFrame>>);
static_assert(std::is_same_v<decltype(renderer::RemoteFrameInterfacesFromBrowser::frame_host),
                            mojo::PendingAssociatedRemote<renderer::RemoteFrameHost>>);
static_assert(std::is_same_v<decltype(ordinary::CreateRemoteChildParams::child_params),
                            std::vector<ordinary::CreateRemoteChildParamsPtr>>);
static_assert(std::is_same_v<decltype(renderer::CreateRemoteChildParams::child_params),
                            blink::Vector<renderer::CreateRemoteChildParamsPtr>>);
static_assert(std::is_same_v<decltype(ordinary::CreateRemoteChildParams::token), blink::RemoteFrameToken>);
static_assert(std::is_same_v<decltype(renderer::CreateRemoteChildParams::token), blink::RemoteFrameToken>);

using OpenURL = void (ordinary::RemoteFrameHost::*)(ordinary::OpenURLParamsPtr);
static_assert(std::is_same_v<decltype(&ordinary::RemoteFrameHost::OpenURL), OpenURL>);
