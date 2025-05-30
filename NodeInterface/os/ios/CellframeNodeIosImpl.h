#include <string>
#include "../../fs_based/CellframeNodeFsBasedImpl.h"

namespace cellframe_node
{

class CellframeNodeIosImpl: public CellframeNodeFsBasedImpl {
    public:
        CellframeNodeIosImpl(std::string address);
};

}    
// namespace cellframe_node 