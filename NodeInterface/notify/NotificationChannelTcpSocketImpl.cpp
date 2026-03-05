#include "NotificationChannelTcpSocketImpl.h"

#include <DapLogCpp/DapLog.h>
#include <DapJsonCpp/DapJsonDocument.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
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
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <poll.h>
#endif

#include <cerrno>
#include <cstring>
#include <chrono>
#include <vector>

#define LOG_TAG "NotifyTcpSocket"

static constexpr int RECONNECT_DELAY_MS = 1000;
static constexpr int POLL_TIMEOUT_MS    = 500;
static constexpr size_t READ_BUF_SIZE   = 8192;

namespace cellframe_node
{
    namespace notify
    {

        NotificationChannelTcpSocketImpl::NotificationChannelTcpSocketImpl(const std::string &addr, int port)
            : CellframeNotificationChannel()
            , m_addr(addr)
            , m_port(port)
        {
#ifdef _WIN32
            initWinsock();
#endif
            dapDebug() << "Notify Channel TCP CTOR - open channel" << addr << ":" << port;
            m_thread = std::thread(&NotificationChannelTcpSocketImpl::ioLoop, this);
        }

        NotificationChannelTcpSocketImpl::~NotificationChannelTcpSocketImpl()
        {
            m_running = false;
            if(m_thread.joinable())
                m_thread.join();
            closeSocket();
        }

        CellframeNotificationChannel::E_NOTIFY_STATUS NotificationChannelTcpSocketImpl::status()
        {
            return m_connected ? CONNECTED : DISCONNECTED;
        }

        bool NotificationChannelTcpSocketImpl::tryConnect()
        {
            closeSocket();

            m_sockfd = ::socket(AF_INET, SOCK_STREAM, 0);
            if(m_sockfd == INVALID_SOCK)
            {
                dapError() << "socket() failed";
                return false;
            }

            struct sockaddr_in sa{};
            sa.sin_family = AF_INET;
            sa.sin_port = htons(static_cast<uint16_t>(m_port));

            if(::inet_pton(AF_INET, m_addr.c_str(), &sa.sin_addr) <= 0)
            {
                struct addrinfo hints{}, *res = nullptr;
                hints.ai_family = AF_INET;
                hints.ai_socktype = SOCK_STREAM;
                if(::getaddrinfo(m_addr.c_str(), nullptr, &hints, &res) != 0 || !res)
                {
                    dapWarning() << "Cannot resolve" << m_addr;
                    closeSocket();
                    return false;
                }
                sa.sin_addr = reinterpret_cast<struct sockaddr_in*>(res->ai_addr)->sin_addr;
                ::freeaddrinfo(res);
            }

            if(::connect(m_sockfd, reinterpret_cast<struct sockaddr*>(&sa), sizeof(sa)) != 0)
            {
                dapWarning() << "connect() to" << m_addr << ":" << m_port << "failed";
                closeSocket();
                return false;
            }

            m_connected = true;
            notifyStatusCallbacks(CONNECTED);
            dapDebug() << "Connected to" << m_addr << ":" << m_port;
            return true;
        }

        void NotificationChannelTcpSocketImpl::closeSocket()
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

        void NotificationChannelTcpSocketImpl::processBuffer(std::string &buf)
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

        void NotificationChannelTcpSocketImpl::ioLoop()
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
