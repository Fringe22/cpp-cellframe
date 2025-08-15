#ifndef CELLFRAME_NODE_NOTIFY_TCP_SOCKET
#define CELLFRAME_NODE_NOTIFY_TCP_SOCKET

#include "../CellframeNode.h"
#include <QObject>
#include <QIODevice>
#include <QTcpSocket>
#include <QLocalSocket>

#include <QJsonDocument>
#include <QJsonParseError>

#include "DapFs.h"
namespace cellframe_node
{
    namespace notify
    {

        namespace fs = dap_fs;

        class NotificationChannelLocalSocketImpl : public QObject, public CellframeNotificationChannel
        {

            Q_OBJECT

        public:
            NotificationChannelLocalSocketImpl(const std::string &addr);
            virtual E_NOTIFY_STATUS status();

        private slots:
            void socketReadyRead();
            void socketStateChanged(QLocalSocket::LocalSocketState socketState);

        private:
            std::string m_addr;
            QLocalSocket *m_socket;
        };

    } // namespace notify
} // namespace cellframe_node

#endif
