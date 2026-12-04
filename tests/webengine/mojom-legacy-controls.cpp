#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

constexpr std::string_view liteCheck = R"(
const {Message, Decoder, deserializeMessageHeader} = mojo.internal;
function roundTrip(ordinal, type, input) {
  const message = new Message(null, 0, mojo.internal.kMessageFlagExpectsResponse,
      ordinal, 77n, type.$.$.structSpec, {input});
  const header = deserializeMessageHeader(new DataView(message.buffer));
  check(header.ordinal === ordinal && header.requestId === 77, 'control header');
  const decoder = new Decoder(new DataView(message.buffer, header.headerSize), []);
  return decoder.decodeStructInline(type.$.$.structSpec).input;
}
const control = mojo.interfaceControl;
const pipe = mojo.pipeControl;
checkIds(control, pipe);
const run = roundTrip(control.RUN_MESSAGE_ID, control.RunMessageParamsSpec, {flushForTesting: {}});
check(run.hasOwnProperty('flushForTesting'), 'flush union');
const peer = roundTrip(pipe.RUN_OR_CLOSE_PIPE_MESSAGE_ID, pipe.RunOrClosePipeMessageParamsSpec,
    {peerAssociatedEndpointClosedEvent: {id: 420, disconnectReason: reason}});
checkPeer(peer.peerAssociatedEndpointClosedEvent);
)";

constexpr std::string_view classicCheck = R"(
const codec = mojo.internal;
function roundTrip(ordinal, type, input) {
  const builder = new codec.MessageV1Builder(ordinal, type.encodedSize,
      codec.kMessageExpectsResponse, 77);
  builder.encodeStruct(type, new type({input}));
  const message = builder.finish();
  const reader = new codec.MessageReader(message);
  check(message.getName() === ordinal && reader.requestID === 77, 'control header');
  const validator = new codec.Validator(message);
  check(validator.validateMessageHeader() === codec.validationError.NONE, 'header validation');
  check(type.validate(validator, message.getHeaderNumBytes()) === codec.validationError.NONE,
      'control payload validation');
  return reader.decodeStruct(type).input;
}
const control = mojo.interfaceControl;
const pipe = mojo.pipeControl;
checkIds(control, pipe);
const run = roundTrip(control.RUN_MESSAGE_ID, control.RunMessageParams,
    new control.RunInput({flushForTesting: new control.FlushForTesting()}));
check(run.flushForTesting instanceof control.FlushForTesting, 'flush union');
const peer = roundTrip(pipe.RUN_OR_CLOSE_PIPE_MESSAGE_ID, pipe.RunOrClosePipeMessageParams,
    new pipe.RunOrClosePipeInput({peerAssociatedEndpointClosedEvent:
      new pipe.PeerAssociatedEndpointClosedEvent({id: 420,
        disconnectReason: new pipe.DisconnectReason(reason)})}));
checkPeer(peer.peerAssociatedEndpointClosedEvent);
)";

constexpr std::string_view sharedChecks = R"(
const reason = {customReason: 17, description: 'closed from peer'};
function check(value, message) {
  if (!value) throw Error(message);
}
function checkIds(control, pipe) {
  check(control.RUN_MESSAGE_ID === 0xffffffff, 'interface control ordinal');
  check(pipe.RUN_OR_CLOSE_PIPE_MESSAGE_ID === 0xfffffffe, 'pipe control ordinal');
}
function checkPeer(peer) {
  check(peer.id === 420 && peer.disconnectReason.customReason === reason.customReason &&
      peer.disconnectReason.description === reason.description, 'nested pipe union');
}
)";

} // namespace

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    const std::string_view mode = argv[1];
    if (mode != "lite" && mode != "classic")
        return 2;
    try {
        std::ifstream source(std::filesystem::path(argv[2]), std::ios::binary);
        std::ofstream fixture(std::filesystem::path(argv[3]), std::ios::binary);
        if (!source || !fixture)
            throw std::runtime_error("Cannot open the Mojo bundle or browser fixture");
        fixture << "<!doctype html><meta charset=utf-8><output id=result>pending</output>\n"
                << (mode == "lite" ? "<script type=module>\n" : "<script>\n")
                << source.rdbuf() << sharedChecks << (mode == "lite" ? liteCheck : classicCheck)
                << "\ndocument.getElementById('result').textContent = 'Mojo control wire checks passed';\n"
                   "</script>\n";
        return fixture ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
