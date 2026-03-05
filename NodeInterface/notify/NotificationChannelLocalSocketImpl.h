#ifndef CELLFRAME_NODE_NOTIFY_LOCAL_SOCKET_IMPL_H
#define CELLFRAME_NODE_NOTIFY_LOCAL_SOCKET_IMPL_H

#include "../CellframeNode.h"
#include <string>
#include <thread>
#include <atomic>

#ifdef _WIN32
#include <winsock2.h>
#include <afunix.h>
typedef SOCKET socket_fd_t;
#define INVALID_SOCK INVALID_SOCKET
#else
typedef int socket_fd_t;
#define INVALID_SOCK (-1)
#endif

namespace cellframe_node
{
    namespace notify
    {

        class NotificationChannelLocalSocketImpl : public CellframeNotificationChannel
        {
        public:
            explicit NotificationChannelLocalSocketImpl(const std::string &addr);
            ~NotificationChannelLocalSocketImpl();
            E_NOTIFY_STATUS status() override;

        private:
            void ioLoop();
            bool tryConnect();
            void closeSocket();
            void processBuffer(std::string &buf);

            std::string m_addr;
            socket_fd_t m_sockfd = INVALID_SOCK;
            std::atomic<bool> m_connected{false};
            std::atomic<bool> m_running{true};
            std::thread m_thread;
        };

    } // namespace notify
} // namespace cellframe_node

#endif
