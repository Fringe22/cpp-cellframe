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

/**
 * @brief System readiness state for command execution
 * Commands should not be executed until the system is Ready
 */
enum class ReadinessState {
    NotInitialized,    // Config not loaded yet
    Configuring,       // Loading config
    Ready              // Ready for command execution
};

extern NodeMode g_node_mode;
extern std::string g_remote_node_addr;
extern std::string g_light_node_addr;
extern ReadinessState g_readiness_state;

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

/// Readiness state management
extern ReadinessState getReadinessState();
extern void setReadinessState(ReadinessState state);
extern bool isReady();
}

#endif // NODEGLOBALS_H
