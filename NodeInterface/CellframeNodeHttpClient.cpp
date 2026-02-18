#include "CellframeNodeHttpClient.h"
#include <DapLogCpp/DapLog.h>
#include <chrono>

#define LOG_TAG "CellframeNodeHttpClient"

// Static member definitions
std::atomic<bool> CellframeNodeHttpClient::s_shuttingDown{false};
std::mutex CellframeNodeHttpClient::s_operationsMutex;
std::vector<CellframeNodeHttpClient::WaitContext*> CellframeNodeHttpClient::s_activeWaits;
std::function<bool()> CellframeNodeHttpClient::s_externalShutdownChecker = nullptr;

CellframeNodeHttpClient::CellframeNodeHttpClient()
{
}

CellframeNodeHttpClient::~CellframeNodeHttpClient()
{
}

std::string CellframeNodeHttpClient::post(const std::string &uri, const std::string &jsonData, bool isUnixSocket)
{
    // Check if shutting down before starting any HTTP operations
    bool externalShutdown = (s_externalShutdownChecker && s_externalShutdownChecker());
    if(s_shuttingDown.load() || externalShutdown)
    {
        dapWarning() << "Aborting HTTP request - application is shutting down";
        return std::string();
    }

    // Unix sockets not supported
    if(isUnixSocket)
    {
        dapWarning() << "Unix sockets are not supported by HttpClient. URI:" << uri;
        return std::string();
    }

    std::string host;
    uint16_t port = 80;
    std::string path = "/";

    // Parse URI
    std::string uriStr = uri;

    // Parse protocol
    if(uriStr.find("https://") == 0)
    {
        dapWarning() << "HTTPS not supported, using HTTP";
        port = 80;
        uriStr = uriStr.substr(8);
    }
    else if(uriStr.find("http://") == 0)
    {
        port = 80;
        uriStr = uriStr.substr(7);
    }

    // Extract host, port and path
    size_t slashPos = uriStr.find('/');
    std::string hostPart;
    if(slashPos != std::string::npos)
    {
        hostPart = uriStr.substr(0, slashPos);
        path = uriStr.substr(slashPos);
    }
    else
    {
        hostPart = uriStr;
        path = "/";
    }

    // Parse host:port
    size_t colonPos = hostPart.find(':');
    if(colonPos != std::string::npos)
    {
        host = hostPart.substr(0, colonPos);
        port = static_cast<uint16_t>(std::stoi(hostPart.substr(colonPos + 1)));
    }
    else
    {
        host = hostPart;
    }

    // Create HTTP client
    HttpClient client(host, port);

    // Check if request is too large
    if(jsonData.size() > 50 * 1024 * 1024)
    {
        dapWarning() << "Request data is very large:" << jsonData.size() << "bytes";
    }

    // Set up wait context for blocking on async request
    WaitContext waitCtx;
    registerWait(&waitCtx);

    // Reset temporary state
    m_tempResponseData.clear();
    m_tempResponseHeaders.clear();
    m_tempResponseStatus = 0;
    m_tempErrorCode = 0;
    m_tempErrorMsg.clear();
    m_tempRequestCompleted = false;
    m_tempRequestError = false;

    // Send POST request
    CellframeNodeHttpClient *self = this;
    client.Post(path, jsonData.data(), jsonData.size(), "application/json",
        [self, &waitCtx](const void *data, size_t dataSize,
                         const std::map<std::string, std::string> &headers, int status)
        {
            self->m_tempResponseStatus = status;
            if(data && dataSize > 0)
            {
                self->m_tempResponseData.assign(static_cast<const char*>(data), dataSize);
            }
            else
            {
                dapDebug() << "Empty response data, status:" << status;
            }
            self->m_tempResponseHeaders = headers;
            self->m_tempRequestCompleted = true;

            {
                std::lock_guard<std::mutex> lock(waitCtx.mtx);
                waitCtx.done = true;
            }
            waitCtx.cv.notify_one();
        },
        [self, &waitCtx](int errorCode, const std::string &errorMsg)
        {
            dapError() << "HTTP error:" << errorCode << errorMsg;
            self->m_tempErrorCode = errorCode;
            self->m_tempErrorMsg = errorMsg;
            self->m_tempRequestError = true;
            self->m_tempRequestCompleted = true;

            {
                std::lock_guard<std::mutex> lock(waitCtx.mtx);
                waitCtx.done = true;
            }
            waitCtx.cv.notify_one();
        });

    // Wait for request to complete with 90s timeout
    {
        std::unique_lock<std::mutex> lock(waitCtx.mtx);
        bool completed = waitCtx.cv.wait_for(lock, std::chrono::seconds(90), [&waitCtx]()
        {
            bool externalShut = (s_externalShutdownChecker && s_externalShutdownChecker());
            return waitCtx.done || s_shuttingDown.load() || externalShut;
        });

        if(!completed && !waitCtx.done)
        {
            dapWarning() << "Request timeout after 90 seconds";
            m_tempRequestError = true;
            m_tempRequestCompleted = true;
        }
        else if(!waitCtx.done && (s_shuttingDown.load() ||
                (s_externalShutdownChecker && s_externalShutdownChecker())))
        {
            dapWarning() << "Aborting request due to application shutdown";
            m_tempRequestError = true;
            m_tempRequestCompleted = true;
        }
    }

    // Unregister wait context
    unregisterWait(&waitCtx);

    // Handle errors
    if(m_tempRequestError)
    {
        dapError() << "Request failed with error";
        return std::string();
    }

    if(m_tempResponseData.empty())
    {
        if(m_tempResponseStatus >= 200 && m_tempResponseStatus < 300)
        {
            dapWarning() << "Status OK but response is empty - possible buffer truncation";
        }
        else
        {
            dapDebug() << "Empty response with status:" << m_tempResponseStatus;
        }
        return std::string();
    }

    return m_tempResponseData;
}

std::string CellframeNodeHttpClient::postJson(const std::string &uri, const std::string &jsonData, bool isUnixSocket)
{
    CellframeNodeHttpClient client;
    return client.post(uri, jsonData, isUnixSocket);
}

void CellframeNodeHttpClient::forceAbortAllOperations()
{
    s_shuttingDown.store(true);

    std::lock_guard<std::mutex> lock(s_operationsMutex);
    for(auto *ctx : s_activeWaits)
    {
        if(ctx)
        {
            {
                std::lock_guard<std::mutex> wlock(ctx->mtx);
                ctx->done = true;
            }
            ctx->cv.notify_one();
        }
    }
}

bool CellframeNodeHttpClient::isShuttingDown()
{
    return s_shuttingDown.load();
}

void CellframeNodeHttpClient::registerWait(WaitContext *ctx)
{
    std::lock_guard<std::mutex> lock(s_operationsMutex);
    s_activeWaits.push_back(ctx);
}

void CellframeNodeHttpClient::unregisterWait(WaitContext *ctx)
{
    std::lock_guard<std::mutex> lock(s_operationsMutex);
    auto it = std::find(s_activeWaits.begin(), s_activeWaits.end(), ctx);
    if(it != s_activeWaits.end())
    {
        s_activeWaits.erase(it);
    }
}

void CellframeNodeHttpClient::setShutdownChecker(std::function<bool()> checker)
{
    std::lock_guard<std::mutex> lock(s_operationsMutex);
    s_externalShutdownChecker = checker;
}
