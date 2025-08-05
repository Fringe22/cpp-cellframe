
#include "NotificationChannelLocalSocketImpl.h"
#include <QDebug>
#include <QThread>
#include <QTimer>
namespace cellframe_node {
namespace notify {

NotificationChannelLocalSocketImpl::NotificationChannelLocalSocketImpl(const std::string &addr):QObject(nullptr),
                                                                                                CellframeNotificationChannel()
{
    qDebug() << "CellframeNode Notify Channel LOCALSOCKET CTOR - "<< QString::fromStdString(addr);

    m_addr = addr;
    m_socket = new QLocalSocket();

    connect(m_socket, &QLocalSocket::stateChanged,
            this, &NotificationChannelLocalSocketImpl::socketStateChanged);


    connect(m_socket, &QLocalSocket::readyRead,
            this, &NotificationChannelLocalSocketImpl::socketReadyRead);

    m_socket->connectToServer(QString::fromStdString(m_addr));
}

void NotificationChannelLocalSocketImpl::socketReadyRead()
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
        if (error.error != QJsonParseError::NoError) {
            qWarning()<<"Notify parse error. " << error.errorString(); // more logs
        }
        else
        {
            notifyAllCallbacks(reply.toJson().toStdString());
        }
    }
}

void NotificationChannelLocalSocketImpl::socketStateChanged(QLocalSocket::LocalSocketState  socketState)
{
    qDebug() << "=== Local Socket state changed "<<socketState;
    if (socketState == QLocalSocket::UnconnectedState)
    {
        QTimer::singleShot(1000, [this]()
        {
            if(!m_addr.empty() && m_socket && m_socket->isValid())
            {
                qDebug() << "=== Try reconnect "<<QString::fromStdString(m_addr);
                m_socket->connectToServer(QString::fromStdString(m_addr));
            }
        });
    }
    notifyStatusCallbacks(status());
}

CellframeNotificationChannel::E_NOTIFY_STATUS NotificationChannelLocalSocketImpl::status()
{
    if (m_socket->state() == QLocalSocket::ConnectedState) return CONNECTED;
    return DISCONNECTED;
}


} //notfy
} //cellframe_node

