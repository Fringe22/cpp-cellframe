#include "CellframeNodeLinuxRemoteImpl.h"
namespace cellframe_node {

CellframeNodeLinuxRemoteImpl::CellframeNodeLinuxRemoteImpl(std::string address)
    : CellframeNodeFsBasedImpl()
{
    setNodeRpcAddress(address);
    setIsRemoteNode(true);
}

} //namespace cellframe_node
