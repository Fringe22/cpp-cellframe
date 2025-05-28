#ifdef _WIN32

#include "../../fs_based/CellframeNodeFsBasedImpl.h"

namespace cellframe_node
{

class CellframeNodeWindowsImpl: public CellframeNodeFsBasedImpl {
    public:
        CellframeNodeWindowsImpl(std::string address);
};

}   // namespace cellframe_node

#endif