#include "CellframeNodeHttpClient.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QTimer>
#include <QMutex>
#include <QMutexLocker>
#include <QList>
#include <memory>

// Static variables for global shutdown management
bool CellframeNodeHttpClient::s_shuttingDown = false;
QMutex CellframeNodeHttpClient::s_operationsMutex;
QList<QEventLoop *> CellframeNodeHttpClient::s_activeEventLoops;
std::function<bool()> CellframeNodeHttpClient::s_externalShutdownChecker = nullptr;

CellframeNodeHttpClient::CellframeNodeHttpClient(QObject *parent)
    : QObject(parent)
{
}

CellframeNodeHttpClient::~CellframeNodeHttpClient()
{
}

// Send a POST request with JSON data and return the response body
std::string CellframeNodeHttpClient::post(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket)
{
    // Check if shutting down before starting any HTTP operations
    bool externalShutdown = (s_externalShutdownChecker && s_externalShutdownChecker());
    if (s_shuttingDown || externalShutdown)
    {
        qWarning() << "CellframeNodeHttpClient: Aborting HTTP request - application is shutting down";
        return std::string();
    }

    // Check if Unix socket is requested - not supported by HttpClient
    if (isUnixSocket)
    {
        qWarning() << "CellframeNodeHttpClient: Unix sockets are not supported by HttpClient. URI:"
                    << QString::fromStdString(uri);
        return std::string();
    }

    QString host;
    quint16 port = 80;
    QString path = "/";

    // Parse URI for TCP connection
    QString uriStr = QString::fromStdString(uri);

    // Parse protocol - ignore https for now since async API doesn't support SSL
    if (uriStr.startsWith("https://"))
    {
        qWarning() << "CellframeNodeHttpClient: HTTPS not supported, using HTTP";
        port = 80;
        uriStr = uriStr.mid(8);
    }
    else if (uriStr.startsWith("http://"))
    {
        port = 80;
        uriStr = uriStr.mid(7);
    }

    // Extract host, port and path
    int slashPos = uriStr.indexOf('/');
    QString hostPart;
    if (slashPos != -1)
    {
        hostPart = uriStr.left(slashPos);
        path = uriStr.mid(slashPos);
    }
    else
    {
        hostPart = uriStr;
        path = "/";
    }

    // Parse host:port
    int colonPos = hostPart.indexOf(':');
    if (colonPos != -1)
    {
        host = hostPart.left(colonPos);
        port = hostPart.mid(colonPos + 1).toUShort();
    }
    else
    {
        host = hostPart;
    }

    // Create HTTP client
    HttpClient client(host, port);

    // Convert QJsonObject to QByteArray
    QByteArray requestData = QJsonDocument(jsonObject).toJson();

    // Check if request is too large
    if (requestData.size() > 50 * 1024 * 1024)
    {
        qWarning() << "CellframeNodeHttpClient: Request data is very large:"
                    << requestData.size() << "bytes";
    }

    // ---- All state is local — no member variables needed ----
    QEventLoop eventLoop;
    QByteArray responseData;
    int responseStatus = 0;
    bool requestCompleted = false;
    bool requestError = false;

    // Shared guard: protects eventLoop and local variables from late dap_worker callbacks.
    // shared_ptr ensures the mutex and flag outlive all lambda captures,
    // even if the dap SDK fires the callback long after post() returns.
    auto loopGuard = std::make_shared<QMutex>();
    auto loopAlive = std::make_shared<bool>(true);

    // Register event loop for potential forced shutdown
    registerActiveEventLoop(&eventLoop);

    // Send POST request — callbacks may fire from dap_worker thread (Thread 6)
    client.Post(path, requestData, "application/json",
        // --- Response callback (called from dap_worker thread) ---
        [loopGuard, loopAlive, &responseData, &responseStatus, &requestCompleted, &eventLoop]
        (const void *data, size_t dataSize, const QMap<QString, QString> &headers, int status)
        {
            Q_UNUSED(headers)
            QMutexLocker lock(loopGuard.get());
            if (!*loopAlive)
            {
                // Event loop already destroyed — skip everything
                return;
            }
            responseStatus = status;
            if (data && dataSize > 0)
            {
                responseData = QByteArray(static_cast<const char *>(data), dataSize);
            }
            else
            {
                qWarning() << "CellframeNodeHttpClient: Empty response data, status:" << status;
            }
            requestCompleted = true;
            eventLoop.quit();
        },
        // --- Error callback (called from dap_worker thread) ---
        [loopGuard, loopAlive, &requestError, &requestCompleted, &eventLoop]
        (int errorCode, const QString &errorMsg)
        {
            QMutexLocker lock(loopGuard.get());
            if (!*loopAlive)
            {
                // Event loop already destroyed — skip everything
                return;
            }
            qWarning() << "CellframeNodeHttpClient: HTTP error:" << errorCode << errorMsg;
            requestError = true;
            requestCompleted = true;
            eventLoop.quit();
        });

    // Timeout timer — runs on eventLoop's thread, safe to access locals directly
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    timeoutTimer.setInterval(90000); // 90 seconds timeout (longer than dap-sdk 60s read timeout)
    connect(&timeoutTimer, &QTimer::timeout, &eventLoop,
        [&requestError, &requestCompleted, &eventLoop]()
        {
            if (!requestCompleted)
            {
                qWarning() << "CellframeNodeHttpClient: Request timeout after 90 seconds";
                requestError = true;
                requestCompleted = true;
                eventLoop.quit();
            }
        });
    timeoutTimer.start();

    // Shutdown checker timer — runs on eventLoop's thread, safe to access locals directly
    QTimer shutdownChecker;
    shutdownChecker.setInterval(100);
    connect(&shutdownChecker, &QTimer::timeout, &eventLoop,
        [&requestError, &requestCompleted, &eventLoop]()
        {
            bool extShutdown = (s_externalShutdownChecker && s_externalShutdownChecker());
            if ((s_shuttingDown || extShutdown) && !requestCompleted)
            {
                qWarning() << "CellframeNodeHttpClient: Aborting request due to application shutdown";
                requestError = true;
                requestCompleted = true;
                eventLoop.quit();
            }
        });
    shutdownChecker.start();

    // Block until request completes, times out, or shutdown detected
    eventLoop.exec();

    // CRITICAL: Invalidate under mutex BEFORE destroying eventLoop.
    // If a late callback from dap_worker thread is currently executing,
    // the mutex ensures we wait for it to finish. After this point,
    // any new callback will see loopAlive=false and skip safely.
    {
        QMutexLocker lock(loopGuard.get());
        *loopAlive = false;
    }

    // Stop timers
    timeoutTimer.stop();
    shutdownChecker.stop();

    // Unregister event loop
    unregisterActiveEventLoop(&eventLoop);

    // Handle results
    if (requestError)
    {
        qWarning() << "CellframeNodeHttpClient: Request failed with error";
        return std::string();
    }

    if (responseData.isEmpty())
    {
        if (responseStatus >= 200 && responseStatus < 300)
        {
            qWarning() << "CellframeNodeHttpClient: Status OK but response is empty"
                        << "- possible buffer truncation";
        }
        else
        {
            qWarning() << "CellframeNodeHttpClient: Empty response with status:" << responseStatus;
        }
        return std::string();
    }

    // Return response data
    return responseData.toStdString();
}

// Static convenience method for quick POST requests
std::string CellframeNodeHttpClient::postJson(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket)
{
    CellframeNodeHttpClient client;
    return client.post(uri, jsonObject, isUnixSocket);
}

void CellframeNodeHttpClient::forceAbortAllOperations()
{
    QMutexLocker locker(&s_operationsMutex);

    // Set global shutdown flag
    s_shuttingDown = true;

    // Force quit all active event loops
    for (QEventLoop *eventLoop : s_activeEventLoops)
    {
        if (eventLoop)
        {
            QTimer::singleShot(0, eventLoop, &QEventLoop::quit);
        }
    }
}

bool CellframeNodeHttpClient::isShuttingDown()
{
    QMutexLocker locker(&s_operationsMutex);
    return s_shuttingDown;
}

void CellframeNodeHttpClient::registerActiveEventLoop(QEventLoop *eventLoop)
{
    QMutexLocker locker(&s_operationsMutex);
    if (eventLoop && !s_activeEventLoops.contains(eventLoop))
    {
        s_activeEventLoops.append(eventLoop);
    }
}

void CellframeNodeHttpClient::unregisterActiveEventLoop(QEventLoop *eventLoop)
{
    QMutexLocker locker(&s_operationsMutex);
    if (eventLoop)
    {
        s_activeEventLoops.removeAll(eventLoop);
    }
}

void CellframeNodeHttpClient::setShutdownChecker(std::function<bool()> checker)
{
    QMutexLocker locker(&s_operationsMutex);
    s_externalShutdownChecker = checker;
}
