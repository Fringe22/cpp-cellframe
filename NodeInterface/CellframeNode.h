#ifndef CELLFRAME_NODE_H
#define CELLFRAME_NODE_H

#include <stdlib.h>
#include <vector>
#include <string>
#include <functional>
#include <memory>
#include <QObject>
#include <QVariantMap>

namespace cellframe_node {
namespace notify {

class CellframeNotificationChannel {
    public: //types
        enum E_NOTIFY_STATUS {
            DISCONNECTED,
            CONNECTED,
        };
        typedef std::function <void(const std::string &data)> notify_callback_t;
        typedef std::function <void(const E_NOTIFY_STATUS &status)> notify_status_callback_t;
    
    public:
        virtual E_NOTIFY_STATUS status() = 0;
        void addNotifyDataCallback(notify_callback_t);
        void addNotifyStatusCallback(notify_status_callback_t);
        void clearAllCallbacks();

    private:
        std::vector <notify_callback_t> m_dataCallbacks = std::vector<notify_callback_t>();
        std::vector <notify_status_callback_t> m_statusCallbacks = std::vector<notify_status_callback_t>();

    protected: 
        void notifyAllCallbacks(const std::string &data);
        void notifyStatusCallbacks(const E_NOTIFY_STATUS &status);
};
    
} // namespace notify

struct CellframeNodeNetwork {
    std::string name;
    bool enabled;
};

struct CellframeNodeVersion {
    std::string name;
    std::string version;
    std::string build_date;
    std::string commit;
};

class ICellframeNode : public QObject {
    Q_OBJECT

    public:
    //read-only methods
        virtual bool nodeInstalled() const = 0; //check installation of node package
        virtual CellframeNodeVersion nodeVersion() const = 0; //get node version string
        virtual bool nodeServiceLoaded() const = 0; //check if node is loaded for autostart
        virtual bool nodeRunning() const = 0;       //check if node process is running
        virtual std::vector<CellframeNodeNetwork> networks() const = 0; //get configured network list
        virtual std::string configValue(const std::string &config,
                                                              const std::string &group,
                                                              const std::string &param) const = 0; //get param value from config
        virtual std::string setConfigValue(const std::string &config,
                                        const std::string &group,
                                        const std::string &param,
                                        const std::string &value) const = 0; //set param value in config

    //write and change node state
        virtual std::string nodeCommand(const std::string& cmd, bool jsonrpc = true) = 0;
        virtual std::string nodeCommand_MAP(const QVariantMap& cmd_map) = 0;
        virtual std::string toolCommand(const std::string& cmd) = 0;
        virtual std::string configCommand(const std::string& cmd) = 0;


    //service commands
        virtual bool nodeServiceLoad() = 0;
        virtual bool nodeServiceUnload() = 0;
        virtual bool nodeProcessStart() = 0;
        virtual bool nodeProcessStop() = 0;
        virtual std::string getWalletPath() const = 0;
    //request notification channel
        virtual std::shared_ptr<notify::CellframeNotificationChannel> openNotificationChannel() = 0;
};

std::shared_ptr<ICellframeNode> getCellframeNodeInterface(std::string node_address);

}   //nampespace cellframe_node

#endif
