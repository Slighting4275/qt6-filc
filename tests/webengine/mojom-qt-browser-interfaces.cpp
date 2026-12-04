#include "qtwebengine/browser/qtwebchannel.mojom.h"
#include "qtwebengine/browser/qtwebenginepage.mojom.h"

#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

class ChannelHost : public qtwebchannel::mojom::WebChannelTransportHost {
 public:
  void DispatchWebChannelMessage(const std::vector<uint8_t>& json) override;
};

class ChannelRenderer : public qtwebchannel::mojom::WebChannelTransportRender {
 public:
  void SetWorldId(uint32_t world_id) override;
  void ResetWorldId() override;
  void DispatchWebChannelMessage(const std::vector<uint8_t>& json, uint32_t world_id) override;
};

class PageRenderer : public qtwebenginepage::mojom::WebEnginePageRenderFrame {
 public:
  void FetchDocumentMarkup(uint64_t request_id, FetchDocumentMarkupCallback callback) override;
  void FetchDocumentInnerText(uint64_t request_id, FetchDocumentInnerTextCallback callback) override;
  void SetBackgroundColor(uint32_t color) override;
};

static_assert(!std::is_abstract_v<ChannelHost>);
static_assert(!std::is_abstract_v<ChannelRenderer>);
static_assert(!std::is_abstract_v<PageRenderer>);
static_assert(std::is_same_v<PageRenderer::FetchDocumentMarkupCallback,
                             base::OnceCallback<void(uint64_t, const std::string&)>>);
static_assert(std::is_same_v<PageRenderer::FetchDocumentMarkupCallback, PageRenderer::FetchDocumentInnerTextCallback>);
