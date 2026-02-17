#pragma once

#include <string>
#include <map>
#include <mutex>
#include <vector>
#include <functional>
#include <condition_variable>
#include <atomic>
#include "HttpClient.h"

/**
 * @brief CellframeNodeHttpClient class - pure C++ wrapper around HttpClient
 * for synchronous JSON-RPC requests to cellframe-node.
 * Uses std::condition_variable instead of QEventLoop for blocking.
 */
class CellframeNodeHttpClient
{
public:
    CellframeNodeHttpClient();
    ~CellframeNodeHttpClient();

    /**
     * @brief Send a POST request with JSON data
     * @param uri URI to send request to
     * @param jsonData Pre-serialized JSON string
     * @param isUnixSocket Whether the URI is a Unix socket (not supported, returns empty)
     * @return Response body as string
     */
    std::string post(const std::string &uri, const std::string &jsonData, bool isUnixSocket = false);

    /**
     * @brief Static convenience method for quick POST requests
     * @param uri URI to send request to
     * @param jsonData Pre-serialized JSON string
     * @param isUnixSocket Whether the URI is a Unix socket
     * @return Response body as string
     */
    static std::string postJson(const std::string &uri, const std::string &jsonData, bool isUnixSocket = false);

    /**
     * @brief Force abort all active HTTP operations immediately
     * Called during application shutdown
     */
    static void forceAbortAllOperations();

    /**
     * @brief Check if application is shutting down
     * @return true if shutdown is in progress
     */
    static bool isShuttingDown();

    /**
     * @brief Set external shutdown checker function
     * @param checker Function that returns true if shutdown is in progress
     */
    static void setShutdownChecker(std::function<bool()> checker);

private:
    /**
     * @brief Context for blocking wait on async HTTP request
     */
    struct WaitContext
    {
        std::mutex mtx;
        std::condition_variable cv;
        bool done = false;
    };

    static std::atomic<bool> s_shuttingDown;
    static std::mutex s_operationsMutex;
    static std::vector<WaitContext*> s_activeWaits;
    static std::function<bool()> s_externalShutdownChecker;

    static void registerWait(WaitContext *ctx);
    static void unregisterWait(WaitContext *ctx);

    // Temporary data for current request
    std::string m_tempResponseData;
    std::map<std::string, std::string> m_tempResponseHeaders;
    int m_tempResponseStatus = 0;
    int m_tempErrorCode = 0;
    std::string m_tempErrorMsg;
    bool m_tempRequestCompleted = false;
    bool m_tempRequestError = false;
};
