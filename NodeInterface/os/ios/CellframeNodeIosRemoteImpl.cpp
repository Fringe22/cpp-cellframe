#include "CellframeNodeIosRemoteImpl.h"

namespace cellframe_node {

CellframeNodeIosRemoteImpl::CellframeNodeIosRemoteImpl(std::string address)
    : CellframeNodeFsBasedImpl()
{
    setNodeRpcAddress(address);
    setIsRemoteNode(true);
}

} //namespace cellframe_node 