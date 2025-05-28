
#ifdef _WIN32
#include "CellframeNodeWindowsRemoteImpl.h"

namespace cellframe_node {

CellframeNodeWindowsRemoteImpl::CellframeNodeWindowsRemoteImpl(std::string address)
    : CellframeNodeFsBasedImpl()
{
    setNodeRpcAddress(address);
    setIsRemoteNode(true);
}
}

#endif