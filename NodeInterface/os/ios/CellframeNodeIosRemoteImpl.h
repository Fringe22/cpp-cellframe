#include <string>
#include "../../fs_based/CellframeNodeFsBasedImpl.h"

namespace cellframe_node
{

class CellframeNodeIosRemoteImpl: public CellframeNodeFsBasedImpl {
    public:
        CellframeNodeIosRemoteImpl(std::string address);
};

}    
// namespace cellframe_node 