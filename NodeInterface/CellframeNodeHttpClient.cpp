#include "CellframeNodeHttpClient.h"
#include <cstdio>
#include <chrono>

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
        fprintf(stderr, "CellframeNodeHttpClient: Aborting HTTP request - application is shutting down\n");
        return std::string();
    }

    // Unix sockets not supported
    if(isUnixSocket)
    {
        fprintf(stderr, "CellframeNodeHttpClient: Unix sockets are not supported by HttpClient. URI: %s\n", uri.c_str());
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
        fprintf(stderr, "CellframeNodeHttpClient: HTTPS not supported, using HTTP\n");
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
        fprintf(stderr, "CellframeNodeHttpClient: Request data is very large: %zu bytes\n", jsonData.size());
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
                fprintf(stderr, "CellframeNodeHttpClient: Empty response data, status: %d\n", status);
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
            fprintf(stderr, "CellframeNodeHttpClient: HTTP error: %d %s\n", errorCode, errorMsg.c_str());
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
            fprintf(stderr, "CellframeNodeHttpClient: Request timeout after 90 seconds\n");
            m_tempRequestError = true;
            m_tempRequestCompleted = true;
        }
        else if(!waitCtx.done && (s_shuttingDown.load() ||
                (s_externalShutdownChecker && s_externalShutdownChecker())))
        {
            fprintf(stderr, "CellframeNodeHttpClient: Aborting request due to application shutdown\n");
            m_tempRequestError = true;
            m_tempRequestCompleted = true;
        }
    }

    // Unregister wait context
    unregisterWait(&waitCtx);

    // Handle errors
    if(m_tempRequestError)
    {
        fprintf(stderr, "CellframeNodeHttpClient: Request failed with error\n");
        return std::string();
    }

    if(m_tempResponseData.empty())
    {
        if(m_tempResponseStatus >= 200 && m_tempResponseStatus < 300)
        {
            fprintf(stderr, "CellframeNodeHttpClient: Status OK but response is empty - possible buffer truncation\n");
        }
        else
        {
            fprintf(stderr, "CellframeNodeHttpClient: Empty response with status: %d\n", m_tempResponseStatus);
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
