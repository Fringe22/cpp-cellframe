#pragma once

#include <map>
#include <string>
#include <functional>
#include <QObject>
#include <QJsonObject>
#include <QMutex>
#include <QList>
#include <QEventLoop>
#include "HttpClient.h"

/**
 * @brief CellframeNodeHttpClient class
 * Wrapper around HttpClient for use in cellframenode module
 * Replaces httplib functionality with dap-sdk HttpClient
 */
class CellframeNodeHttpClient : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructor
     * @param parent Parent object
     */
    explicit CellframeNodeHttpClient(QObject *parent = nullptr);

    /**
     * @brief Destructor
     */
    virtual ~CellframeNodeHttpClient();

    /**
     * @brief Send a POST request with JSON data
     * @param uri URI to send request to
     * @param jsonObject JSON data to send
     * @param isUnixSocket Whether the URI is a Unix socket
     * @return Response body as string
     */
    std::string post(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket = false);

    /**
     * @brief Static convenience method for quick POST requests
     * @param uri URI to send request to
     * @param jsonObject JSON data to send
     * @param isUnixSocket Whether the URI is a Unix socket
     * @return Response body as string
     */
    static std::string postJson(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket = false);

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
     * This allows external components to provide shutdown status without creating dependencies
     * @param checker Function that returns true if shutdown is in progress
     */
    static void setShutdownChecker(std::function<bool()> checker);

private:
    /// Global shutdown flag
    static bool s_shuttingDown;
    
    /// Mutex for thread-safe access to active operations
    static QMutex s_operationsMutex;
    
    /// List of active event loops that can be forcefully quit
    static QList<QEventLoop*> s_activeEventLoops;
    
    /// External shutdown checker function (dependency injection)
    static std::function<bool()> s_externalShutdownChecker;
    
    /**
     * @brief Register an active event loop
     * @param eventLoop Event loop to register
     */
    static void registerActiveEventLoop(QEventLoop* eventLoop);
    
    /**
     * @brief Unregister an active event loop
     * @param eventLoop Event loop to unregister
     */
    static void unregisterActiveEventLoop(QEventLoop* eventLoop);

private slots:
    /**
     * @brief Handle HTTP response callback
     * @param data Response data
     * @param dataSize Size of response data
     * @param headers Response headers
     * @param status HTTP status code
     */
    void onHttpResponse(const void *data, size_t dataSize, const std::map<std::string, std::string> &headers, int status);

    /**
     * @brief Handle HTTP error callback
     * @param errorCode Error code
     * @param errorMsg Error message
     */
    void onHttpError(int errorCode, const std::string &errorMsg);

    /**
     * @brief Handle timeout callback
     */
    void onTimeout();

    /**
     * @brief Handle shutdown checker callback
     */
    void onShutdownCheck();

private:
    // Temporary data for callbacks
    QByteArray m_tempResponseData;
    std::map<std::string, std::string> m_tempResponseHeaders;
    int m_tempResponseStatus = 0;
    int m_tempErrorCode = 0;
    QString m_tempErrorMsg;
    QEventLoop* m_tempEventLoop = nullptr;
    bool m_tempRequestCompleted = false;
    bool m_tempRequestError = false;
};