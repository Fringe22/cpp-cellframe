#include "CellframeNodeMacosRemoteImpl.h"

namespace cellframe_node {

CellframeNodeMacosRemoteImpl::CellframeNodeMacosRemoteImpl(std::string address)
    : CellframeNodeFsBasedImpl()
{
    setNodeRpcAddress(address);
    setIsRemoteNode(true);
}

} //namespace celflrame_node
