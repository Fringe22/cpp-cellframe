#include "CellframeNodeIosImpl.h"
#include <filesystem>

namespace cellframe_node {

namespace fs = std::filesystem;
namespace dap_fs = std::filesystem;

CellframeNodeIosImpl::CellframeNodeIosImpl(std::string address)
    : CellframeNodeFsBasedImpl() {
  // Configure paths for iOS application bundle and documents directory
  // iOS apps run in sandboxed containers with specific path structures
  configure(dap_fs::path("/var/mobile/Containers/Bundle/Application/"
                         "CellframeNode.app/cellframe-node"),
            dap_fs::path("/var/mobile/Containers/Bundle/Application/"
                         "CellframeNode.app/cellframe-node-cli"),
            dap_fs::path("/var/mobile/Containers/Bundle/Application/"
                         "CellframeNode.app/cellframe-node-config"),
            dap_fs::path("/var/mobile/Containers/Bundle/Application/"
                         "CellframeNode.app/cellframe-node-tool"),
            dap_fs::path("/var/mobile/Containers/Data/Application/"
                         "CellframeNode/Documents/etc/"),
            dap_fs::path("/var/mobile/Containers/Data/Application/"
                         "CellframeNode/Documents/var/lib/wallet"));
}

} // namespace cellframe_node