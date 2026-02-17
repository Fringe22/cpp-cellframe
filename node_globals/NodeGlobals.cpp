#include "NodeGlobals.h"
#include "Helpers/CommandKeys.h"
#include <QDebug>

namespace DapNodeMode {

NodeMode g_node_mode = REMOTE;
std::string g_remote_node_addr = "";
std::string g_light_node_addr = "rpc.cellframe.net";
ReadinessState g_readiness_state = ReadinessState::NotInitialized;

NodeMode getNodeMode()
{
    return g_node_mode;
}

void setNodeMode(NodeMode mode)
{
    g_node_mode = mode;
}

void resetNodeMode()
{
    setNodeMode(NodeMode::LIGHT);
}

std::string getRPCAddress()
{
    switch (g_node_mode) {
    case NodeMode::LOCAL:
        break;
    case NodeMode::REMOTE:
        return g_remote_node_addr;
    case NodeMode::LIGHT:
        return g_light_node_addr;
    default:
        break;
    }
    return "";
}

void setRPCAddress(std::string address)
{
    switch (g_node_mode) {
    case NodeMode::LOCAL:
        break;
    case NodeMode::REMOTE:
        setRPCAddressRemote(address);
        break;
    case NodeMode::LIGHT:
        setRPCAddressLight(address);
        break;
    default:
        break;
    }
}

void resetRPCAddress()
{
    g_remote_node_addr = "";
    g_light_node_addr = "rpc.cellframe.net";
}

QString getNodeUrl()
{
    if(g_node_mode == NodeMode::LOCAL)
    {
        return Dap::NodeMode::LOCAL_MODE;
    }
    return QString::fromStdString(getRPCAddress()).simplified();
}

QString getNodeModeString()
{
    switch (g_node_mode) {
    case NodeMode::LOCAL:
        return Dap::NodeMode::LOCAL_MODE;
    case NodeMode::REMOTE:
        return Dap::NodeMode::REMOTE_MODE;
    case NodeMode::LIGHT:
        return Dap::NodeMode::LIGHT_MODE;
    default:
        break;
    }
    return Dap::NodeMode::LOCAL_MODE;
}

void setRPCAddressLight(std::string address)
{
    g_light_node_addr = address;
}

void setRPCAddressRemote(std::string address)
{
    g_remote_node_addr = address;
}

// Readiness state management
ReadinessState getReadinessState()
{
    return g_readiness_state;
}

void setReadinessState(ReadinessState state)
{
    qInfo() << "[NodeGlobals] Readiness state changed:" 
            << (state == ReadinessState::NotInitialized ? "NotInitialized" :
                state == ReadinessState::Configuring ? "Configuring" : "Ready");
    g_readiness_state = state;
}

bool isReady()
{
    return g_readiness_state == ReadinessState::Ready;
}

}

