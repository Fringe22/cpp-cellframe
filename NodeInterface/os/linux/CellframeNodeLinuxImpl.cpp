#include "CellframeNodeLinuxImpl.h"
#include "DapFs.h"
namespace cellframe_node {

namespace fs = dap_fs;

CellframeNodeLinuxImpl::CellframeNodeLinuxImpl(std::string address)
    : CellframeNodeFsBasedImpl()
{
    configure(  fs::path("/opt/cellframe-node/bin/cellframe-node"),
              fs::path("/opt/cellframe-node/bin/cellframe-node-cli"),
              fs::path("/opt/cellframe-node/bin/cellframe-node-config"),
              fs::path("/opt/cellframe-node/bin/cellframe-node-tool"),
              fs::path("/opt/cellframe-node/etc/"),
              fs::path("/opt/cellframe-node/var/lib/wallet")
              );

}

} //namespace cellframe_node
