#include "NotificationChannelLocalSocketImpl.h"

#include <DapLogCpp/DapLog.h>
#include <DapJsonCpp/DapJsonDocument.h>

#ifdef _WIN32
#include <winsock2.h>
#include <afunix.h>
#pragma comment(lib, "ws2_32.lib")
static void initWinsock()
{
    static bool done = false;
    if(!done)
    {
        WSADATA wd;
        WSAStartup(MAKEWORD(2, 2), &wd);
        done = true;
    }
}
#else
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <poll.h>
#endif

#include <cerrno>
#include <cstring>
#include <chrono>
#include <vector>

#define LOG_TAG "NotifyLocalSocket"

static constexpr int RECONNECT_DELAY_MS = 1000;
static constexpr int POLL_TIMEOUT_MS    = 500;
static constexpr size_t READ_BUF_SIZE   = 8192;

namespace cellframe_node
{
    namespace notify
    {

        NotificationChannelLocalSocketImpl::NotificationChannelLocalSocketImpl(const std::string &addr)
            : CellframeNotificationChannel()
            , m_addr(addr)
        {
#ifdef _WIN32
            initWinsock();
#endif
            dapDebug() << "Notify Channel LOCALSOCKET CTOR -" << addr;
            m_thread = std::thread(&NotificationChannelLocalSocketImpl::ioLoop, this);
        }

        NotificationChannelLocalSocketImpl::~NotificationChannelLocalSocketImpl()
        {
            m_running = false;
            if(m_thread.joinable())
                m_thread.join();
            closeSocket();
        }

        CellframeNotificationChannel::E_NOTIFY_STATUS NotificationChannelLocalSocketImpl::status()
        {
            return m_connected ? CONNECTED : DISCONNECTED;
        }

        bool NotificationChannelLocalSocketImpl::tryConnect()
        {
            closeSocket();

            m_sockfd = ::socket(AF_UNIX, SOCK_STREAM, 0);
            if(m_sockfd == INVALID_SOCK)
            {
                dapError() << "socket() failed";
                return false;
            }

            struct sockaddr_un addr{};
            addr.sun_family = AF_UNIX;

            if(m_addr.size() >= sizeof(addr.sun_path))
            {
                dapError() << "Unix socket path too long:" << m_addr;
                closeSocket();
                return false;
            }
            std::strncpy(addr.sun_path, m_addr.c_str(), sizeof(addr.sun_path) - 1);

            if(::connect(m_sockfd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0)
            {
                dapWarning() << "connect() to" << m_addr << "failed";
                closeSocket();
                return false;
            }

            m_connected = true;
            notifyStatusCallbacks(CONNECTED);
            dapDebug() << "Connected to" << m_addr;
            return true;
        }

        void NotificationChannelLocalSocketImpl::closeSocket()
        {
            if(m_sockfd != INVALID_SOCK)
            {
#ifdef _WIN32
                ::closesocket(m_sockfd);
#else
                ::close(m_sockfd);
#endif
                m_sockfd = INVALID_SOCK;
            }
            if(m_connected.exchange(false))
                notifyStatusCallbacks(DISCONNECTED);
        }

        void NotificationChannelLocalSocketImpl::processBuffer(std::string &buf)
        {
            size_t pos = 0;
            while(pos < buf.size())
            {
                size_t end = buf.find('\0', pos);
                std::string chunk = (end == std::string::npos)
                    ? buf.substr(pos) : buf.substr(pos, end - pos);

                if(!chunk.empty())
                {
                    if(chunk.back() != '}')
                        chunk.pop_back();
                    if(!chunk.empty() && chunk.front() != '{')
                        chunk.erase(0, 1);

                    if(!chunk.empty())
                    {
                        auto doc = DapJsonDocument::fromJson(chunk);
                        if(doc.hasError())
                            dapWarning() << "Notify parse error:" << doc.errorString();
                        else
                            notifyAllCallbacks(doc.toJson());
                    }
                }

                if(end == std::string::npos)
                    break;
                pos = end + 1;
            }
            buf.clear();
        }

        void NotificationChannelLocalSocketImpl::ioLoop()
        {
            std::vector<char> readBuf(READ_BUF_SIZE);
            std::string accum;

            while(m_running)
            {
                if(!m_connected)
                {
                    if(!tryConnect())
                    {
                        std::this_thread::sleep_for(std::chrono::milliseconds(RECONNECT_DELAY_MS));
                        continue;
                    }
                }

#ifdef _WIN32
                WSAPOLLFD pfd{};
                pfd.fd = m_sockfd;
                pfd.events = POLLIN;
                int ret = ::WSAPoll(&pfd, 1, POLL_TIMEOUT_MS);
#else
                struct pollfd pfd{};
                pfd.fd = m_sockfd;
                pfd.events = POLLIN;
                int ret = ::poll(&pfd, 1, POLL_TIMEOUT_MS);
#endif

                if(ret < 0)
                {
#ifndef _WIN32
                    if(errno == EINTR)
                        continue;
#endif
                    dapError() << "poll() error";
                    closeSocket();
                    continue;
                }

                if(ret == 0)
                    continue;

                if(pfd.revents & (POLLERR | POLLHUP | POLLNVAL))
                {
                    dapWarning() << "Socket error/hangup, reconnecting...";
                    closeSocket();
                    std::this_thread::sleep_for(std::chrono::milliseconds(RECONNECT_DELAY_MS));
                    continue;
                }

                if(pfd.revents & POLLIN)
                {
                    int n = ::recv(m_sockfd, readBuf.data(), static_cast<int>(readBuf.size()), 0);
                    if(n <= 0)
                    {
                        if(n == 0)
                            dapDebug() << "Server closed connection";
                        else
                            dapWarning() << "recv() error";
                        closeSocket();
                        std::this_thread::sleep_for(std::chrono::milliseconds(RECONNECT_DELAY_MS));
                        continue;
                    }
                    accum.append(readBuf.data(), static_cast<size_t>(n));
                    processBuffer(accum);
                }
            }
        }

    } // namespace notify
} // namespace cellframe_node
