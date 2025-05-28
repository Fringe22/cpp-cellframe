#include "CellframeNodeMacosImpl.h"

namespace cellframe_node {

CellframeNodeMacosImpl::CellframeNodeMacosImpl(std::string address)
    : CellframeNodeFsBasedImpl()
{
    configure(  fs::path("/Applications/CellframeNode.app/Contents/MacOS/cellframe-node"),
              fs::path("/Applications/CellframeNode.app/Contents/MacOS/cellframe-node-cli"),
              fs::path("/Applications/CellframeNode.app/Contents/MacOS/cellframe-node-config"),
              fs::path("/Applications/CellframeNode.app/Contents/MacOS/cellframe-node-tool"),
              fs::path("/Library/Application\ Support/CellframeNode/etc/"),
              fs::path("/Library/Application\ Support/CellframeNode/var/lib/wallet")
              );
}

} //namespace celflrame_node
