#include <iostream>
#include "CellframeNode.h"
#include "Helpers/CommandKeys.h"

#if (defined (LINUX) || defined (__linux__))
#include "./os/linux/CellframeNodeLinuxImpl.h"
#include "./os/linux/CellframeNodeLinuxRemoteImpl.h"
#endif

#ifdef Q_OS_WINDOWS
#include "./os/windows/CellframeNodeWindowsImpl.h"
#include "./os/windows/CellframeNodeWindowsRemoteImpl.h"
#endif

#ifdef Q_OS_MACOS
#include "./os/macos/CellframeNodeMacosImpl.h"
#include "./os/macos/CellframeNodeMacosRemoteImpl.h"
#endif

#ifdef Q_OS_IOS
#include "./os/ios/CellframeNodeIosImpl.h"
#include "./os/ios/CellframeNodeIosRemoteImpl.h"
#endif

namespace cellframe_node {



std::shared_ptr<ICellframeNode> getCellframeNodeInterface(std::string node_address)
{
#if (defined (LINUX) || defined (__linux__))
//        std::cout << "Requested Linux Node interface to "<<node_address<<std::endl;
    if(node_address == Dap::NodeMode::LOCAL_MODE.toStdString())
    {
        return std::shared_ptr<ICellframeNode> (new CellframeNodeLinuxImpl(node_address));
    }
    return std::shared_ptr<ICellframeNode> (new CellframeNodeLinuxRemoteImpl(node_address));

#endif

    #if (defined (_WIN32))
//        std::cout << "Requested Windows Node interface to "<<node_address<<std::endl;
    if(node_address == Dap::NodeMode::LOCAL_MODE.toStdString())
    {
        return std::shared_ptr<ICellframeNode> (new CellframeNodeWindowsImpl(node_address));
    }
    return std::shared_ptr<ICellframeNode> (new CellframeNodeWindowsRemoteImpl(node_address));

    #endif

    #if (defined (Q_OS_MACOS))
//        std::cout << "Requested MacOS Node interface to "<<node_address<<std::endl;
        if(node_address == Dap::NodeMode::LOCAL_MODE.toStdString())
        {
            return std::shared_ptr<ICellframeNode> (new CellframeNodeMacosImpl(node_address));
        }
        return std::shared_ptr<ICellframeNode> (new CellframeNodeMacosRemoteImpl(node_address));

    #endif

    #if (defined (Q_OS_IOS))
//        std::cout << "Requested iOS Node interface to "<<node_address<<std::endl;
        if(node_address == Dap::NodeMode::LOCAL_MODE.toStdString())
        {
            return std::shared_ptr<ICellframeNode> (new CellframeNodeIosImpl(node_address));
        }
        return std::shared_ptr<ICellframeNode> (new CellframeNodeIosRemoteImpl(node_address));

    #endif
}

namespace notify
{

void CellframeNotificationChannel::clearAllCallbacks()
{
    this->m_dataCallbacks.clear();
    this->m_statusCallbacks.clear();
}

void CellframeNotificationChannel::addNotifyDataCallback(CellframeNotificationChannel::notify_callback_t callback)
{
    this->m_dataCallbacks.push_back(callback);
}

void CellframeNotificationChannel::addNotifyStatusCallback(notify_status_callback_t callback)
{
    this->m_statusCallbacks.push_back(callback);
}

void CellframeNotificationChannel::notifyAllCallbacks(const std::string &data)
{
    for (const auto &callback : m_dataCallbacks) callback(data);
}

void CellframeNotificationChannel::notifyStatusCallbacks(const E_NOTIFY_STATUS &status)
{
    for (const auto &callback : m_statusCallbacks) callback(status);
}

} // namespace notify


}
