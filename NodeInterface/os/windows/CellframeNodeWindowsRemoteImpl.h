#ifdef _WIN32

#include "../../fs_based/CellframeNodeFsBasedImpl.h"

namespace cellframe_node
{

class CellframeNodeWindowsRemoteImpl: public CellframeNodeFsBasedImpl {
    public:
        CellframeNodeWindowsRemoteImpl(std::string address);
};

}   // namespace cellframe_node

#endif