#ifndef CELLFRAME_NODE_NOTIFY_LOCAL_SOCKET
#define CELLFRAME_NODE_NOTIFY_LOCAL_SOCKET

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

        class NotificationChannelTcpSocketImpl : public QObject, public CellframeNotificationChannel
        {

            Q_OBJECT

        public:
            NotificationChannelTcpSocketImpl(const std::string &addr, int port);
            virtual E_NOTIFY_STATUS status();

        private slots:
            void socketReadyRead();
            void socketStateChanged(QAbstractSocket::SocketState socketState);

        private:
            std::string m_addr;
            int m_port;
            QTcpSocket *m_socket;
        };

    } // namespace notify
} // namespace cellframe_node

#endif
