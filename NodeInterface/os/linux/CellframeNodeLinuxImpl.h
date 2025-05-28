#pragma once

#include "../../fs_based/CellframeNodeFsBasedImpl.h"

namespace cellframe_node
{

class CellframeNodeLinuxImpl: public CellframeNodeFsBasedImpl {
    public:
        CellframeNodeLinuxImpl(std::string address);
};

}    
// namespace cellframe_node

