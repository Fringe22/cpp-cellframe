#ifndef NODEGLOBALS_H
#define NODEGLOBALS_H

#include <QtGlobal>
#include <string>

namespace DapNodeMode {

enum NodeMode{
    LOCAL = 0,
    REMOTE,
    LIGHT
};

extern NodeMode g_node_mode;
extern std::string g_remote_node_addr;
extern std::string g_light_node_addr;

extern NodeMode getNodeMode();
extern QString getNodeModeString();
extern QString getNodeUrl();
extern void setNodeMode(NodeMode mode);
extern void resetNodeMode();

extern std::string getRPCAddress();
extern void setRPCAddress(std::string address);
extern void resetRPCAddress();
/// for init
extern void setRPCAddressLight(std::string address);
extern void setRPCAddressRemote(std::string address);
}

#endif // NODEGLOBALS_H
