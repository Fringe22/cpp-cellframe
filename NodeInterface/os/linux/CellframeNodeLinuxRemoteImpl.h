#pragma once

#include "../../fs_based/CellframeNodeFsBasedImpl.h"

namespace cellframe_node
{

class CellframeNodeLinuxRemoteImpl: public CellframeNodeFsBasedImpl {
    public:
        CellframeNodeLinuxRemoteImpl(std::string address);
};

}    
// namespace cellframe_node

