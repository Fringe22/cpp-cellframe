#ifndef CELLFRAME_NODE_FS_BASED_IMPL
#define CELLFRAME_NODE_FS_BASED_IMPL

#include <QObject>
#include <QIODevice>
#include <QTcpSocket>
#include <QLocalSocket>
#include <QVariantMap>

#include "../notify/NotificationChannelLocalSocketImpl.h"
#include "../notify/NotificationChannelTcpSocketImpl.h"
#include "../CellframeNode.h"
#include "dap_common.h"

#include "DapFs.h"
namespace cellframe_node
{

namespace fs = dap_fs;

class CellframeNodeFsBasedImpl: public ICellframeNode {
    public:
        CellframeNodeFsBasedImpl();
        
        bool nodeInstalled() const override; //check installation of node package
        CellframeNodeVersion nodeVersion() const override; //get node version string
        bool nodeServiceLoaded() const override; //check if node is loaded for autostart
        bool nodeRunning() const override;       //check if node process is running
        std::vector<CellframeNodeNetwork> networks() const override; //node networks status
        std::string configValue(const std::string &config,
                                        const std::string &group,
                                        const std::string &param) const override; //get configuration value from node
        std::string setConfigValue(const std::string &config,
                                        const std::string &group,
                                        const std::string &param,
                                        const std::string &value) const override; //set configuration value in node

    //write and change node state
        std::string nodeCommand(const std::string& cmd, bool jsonrpc = true) override;
        std::string nodeCommand_MAP(const QVariantMap &cmd_map) override;
        std::string toolCommand(const std::string& cmd) override;
        std::string configCommand(const std::string& cmd) override;

        bool nodeServiceLoad() override;
        bool nodeServiceUnload() override;
        bool nodeProcessStart() override;
        bool nodeProcessStop() override;

        std::shared_ptr<notify::CellframeNotificationChannel> openNotificationChannel() override;
        std::string getWalletPath() const override { return wallet_path.generic_string(); }
    protected:

        void configure(const fs::path &node_bin_path,
                                const fs::path &node_cli_path,
                                const fs::path &node_config_path,
                                const fs::path &node_tool_path,
                                const fs::path &node_maincfg_relative_path,
                                const fs::path &node_wallet_path);


        void setNodeRpcAddress(const std::string& addr);
        void setIsRemoteNode(bool isRemote) { m_remoteNode = isRemote; }
    protected:

        static const std::string REMOTE_NODE_ADDR;

    private:

        fs::path node_bin_path;
        fs::path node_cli_path;
        fs::path node_config_path;
        fs::path node_tool_path;
        fs::path node_maincfg_relative_path;
        fs::path wallet_path;

        std::string m_node_rpc_addr = "";
        bool m_remoteNode = false;
};

}    
// namespace cellframe_node

#endif
