#include "NotificationChannelTcpSocketImpl.h"
#include <QDebug>
#include <QTimer>
#include <QPointer>

namespace cellframe_node
{
    namespace notify
    {

        NotificationChannelTcpSocketImpl::NotificationChannelTcpSocketImpl(const std::string &addr, int port) : QObject(nullptr),
                                                                                                                CellframeNotificationChannel()
        {
            qDebug() << "CellframeNode Notify Channel TCP CTOR - open channel " << QString::fromStdString(addr) << ":" << port;

            m_addr = addr;
            m_port = port;
            m_socket = new QTcpSocket();

            connect(m_socket, &QTcpSocket::stateChanged,
                    this, &NotificationChannelTcpSocketImpl::socketStateChanged);

            connect(m_socket, &QTcpSocket::readyRead,
                    this, &NotificationChannelTcpSocketImpl::socketReadyRead);

            m_socket->connectToHost(QString::fromStdString(m_addr), m_port);
        }

        void NotificationChannelTcpSocketImpl::socketReadyRead()
        {
            QByteArray data = m_socket->readAll();
            if (data[data.length() - 1] != '}')
                data = data.left(data.length() - 1);

            if (data[0] != '{')
                data = data.right(data.length() - 1);

            QByteArrayList list = data.split('\x00');

            for (int i = 0; i < list.length(); ++i)
            {
                QJsonParseError error;
                QJsonDocument reply = QJsonDocument::fromJson(list[i], &error);
                if (error.error != QJsonParseError::NoError)
                {
                    qWarning() << "Notify parse error. " << error.errorString(); // more logs
                }
                else
                {
                    notifyAllCallbacks(reply.toJson().toStdString());
                }
            }
        }

        void NotificationChannelTcpSocketImpl::socketStateChanged(QAbstractSocket::SocketState socketState)
        {
            if (socketState == QTcpSocket::UnconnectedState)
            {
                QPointer<NotificationChannelTcpSocketImpl> self(this);
                QTimer::singleShot(1000, [self]()
                {
                    if(!self.isNull() && !self->m_addr.empty() && self->m_port && self->m_socket)
                    {
                        qDebug() << "=== Try reconnect "<<QString::fromStdString(self->m_addr);
                        self->m_socket->connectToHost(QString::fromStdString(self->m_addr), self->m_port);
                    }
                });
            }
            notifyStatusCallbacks(status());
        }

        CellframeNotificationChannel::E_NOTIFY_STATUS NotificationChannelTcpSocketImpl::NotificationChannelTcpSocketImpl::status()
        {
            if (m_socket->state() == QTcpSocket::ConnectedState)
                return CONNECTED;
            return DISCONNECTED;
        }

    } // namespace notify
} // namespace cellframe-node
