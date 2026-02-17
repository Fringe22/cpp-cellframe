#include <iostream>
#include "CellframeNode.h"

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if (defined(LINUX) || defined(__linux__))
#include "./os/linux/CellframeNodeLinuxImpl.h"
#include "./os/linux/CellframeNodeLinuxRemoteImpl.h"
#endif

#if defined(_WIN32)
#include "./os/windows/CellframeNodeWindowsImpl.h"
#include "./os/windows/CellframeNodeWindowsRemoteImpl.h"
#endif

#if defined(__APPLE__) && TARGET_OS_OSX && !TARGET_OS_IOS
#include "./os/macos/CellframeNodeMacosImpl.h"
#include "./os/macos/CellframeNodeMacosRemoteImpl.h"
#endif

#if defined(__APPLE__) && TARGET_OS_IOS
#include "./os/ios/CellframeNodeIosImpl.h"
#include "./os/ios/CellframeNodeIosRemoteImpl.h"
#endif

namespace cellframe_node {

std::shared_ptr<ICellframeNode> getCellframeNodeInterface(std::string node_address)
{
#if (defined(LINUX) || defined(__linux__))
    if(node_address == "local")
    {
        return std::shared_ptr<ICellframeNode>(new CellframeNodeLinuxImpl(node_address));
    }
    return std::shared_ptr<ICellframeNode>(new CellframeNodeLinuxRemoteImpl(node_address));
#endif

#if defined(_WIN32)
    if(node_address == "local")
    {
        return std::shared_ptr<ICellframeNode>(new CellframeNodeWindowsImpl(node_address));
    }
    return std::shared_ptr<ICellframeNode>(new CellframeNodeWindowsRemoteImpl(node_address));
#endif

#if defined(__APPLE__) && TARGET_OS_OSX && !TARGET_OS_IOS
    if(node_address == "local")
    {
        return std::shared_ptr<ICellframeNode>(new CellframeNodeMacosImpl(node_address));
    }
    return std::shared_ptr<ICellframeNode>(new CellframeNodeMacosRemoteImpl(node_address));
#endif

#if defined(__APPLE__) && TARGET_OS_IOS
    if(node_address == "local")
    {
        return std::shared_ptr<ICellframeNode>(new CellframeNodeIosImpl(node_address));
    }
    return std::shared_ptr<ICellframeNode>(new CellframeNodeIosRemoteImpl(node_address));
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
    for(const auto &callback : m_dataCallbacks) callback(data);
}

void CellframeNotificationChannel::notifyStatusCallbacks(const E_NOTIFY_STATUS &status)
{
    for(const auto &callback : m_statusCallbacks) callback(status);
}

} // namespace notify

}
