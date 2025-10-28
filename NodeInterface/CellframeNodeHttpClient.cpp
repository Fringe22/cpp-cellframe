#include "CellframeNodeHttpClient.h"
#include "SafeHttpClientGuard.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QTimer>
#include <QMutex>
#include <QList>
#include <QPointer>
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
        return std::string(); // Return empty string immediately
    }

    // Check if Unix socket is requested - not supported by HttpClient
    if (isUnixSocket)
    {
        qWarning() << "CellframeNodeHttpClient: Unix sockets are not supported by HttpClient. URI:" << QString::fromStdString(uri);
        return std::string(); // Return empty string for Unix socket requests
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
        port = 80;              // Use HTTP port instead
        uriStr = uriStr.mid(8); // Remove "https://"
    }
    else if (uriStr.startsWith("http://"))
    {
        port = 80;
        uriStr = uriStr.mid(7); // Remove "http://"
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
    { // 50MB limit
        qWarning() << "CellframeNodeHttpClient: Request data is very large:" << requestData.size() << "bytes";
    }

    // Track connection lifecycle to prevent crashes on timeout races
    auto connectionGuard = std::make_shared<HttpConnectionGuard>(
        QString("POST %1:%2%3").arg(host).arg(port).arg(path)
    );
    qDebug() << "[SafeHttp] Starting request, connection ID:" << connectionGuard->connectionId();

    // Set up event loop to make async request synchronous
    QEventLoop eventLoop;

    // Register event loop for potential forced shutdown
    registerActiveEventLoop(&eventLoop);

    // Store event loop pointer atomically (SDK callbacks run in different thread)
    m_tempEventLoop.store(&eventLoop, std::memory_order_release);
    m_tempRequestCompleted = false;
    m_tempRequestError = false;

    QPointer<CellframeNodeHttpClient> self(this);
    
    client.Post(path, requestData, "application/json", 
        [self, connectionGuard](const void *data, size_t dataSize, const QMap<QString, QString> &headers, int status)
        {
            // NOTE: Callback runs in SDK worker thread
            if (!self.isNull() && self->m_tempEventLoop.load(std::memory_order_acquire)) {
                if (connectionGuard->isSafe()) {
                    qDebug() << "[SafeHttp] Response received, connection ID:" << connectionGuard->connectionId();
                    self->onHttpResponse(data, dataSize, headers, status);
                    connectionGuard->markCompleted();
                } else {
                    qWarning() << "[SafeHttp] Ignoring response for already timed-out connection:" 
                               << connectionGuard->connectionId();
                }
            }
        }, 
        [self, connectionGuard](int errorCode, const QString &errorMsg)
        {
            // NOTE: Callback runs in SDK worker thread
            if (!self.isNull() && self->m_tempEventLoop.load(std::memory_order_acquire)) {
                qWarning() << "[SafeHttp] Error on connection ID:" << connectionGuard->connectionId() 
                           << "Error:" << errorCode << errorMsg;
                self->onHttpError(errorCode, errorMsg);
                connectionGuard->markCompleted();
            }
        });

    // Timeout protection (reduced from 90s to 45s)
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    timeoutTimer.setInterval(SAFE_HTTP_TIMEOUT_MS);
    connect(&timeoutTimer, &QTimer::timeout, this, [this, connectionGuard]() {
        connectionGuard->markTimedOut();
        onTimeout();
    });
    timeoutTimer.start();

    // Add shutdown checker timer (checks every 100ms)
    QTimer shutdownChecker;
    shutdownChecker.setInterval(100);
    connect(&shutdownChecker, &QTimer::timeout, this, &CellframeNodeHttpClient::onShutdownCheck);
    shutdownChecker.start();

    // Wait for request to complete
    eventLoop.exec();

    // Stop timers
    timeoutTimer.stop();
    shutdownChecker.stop();

    unregisterActiveEventLoop(&eventLoop);
    
    // Clear event loop pointer before it goes out of scope
    m_tempEventLoop.store(nullptr, std::memory_order_release);

    qDebug() << "[SafeHttp] Request completed, connection ID:" << connectionGuard->connectionId()
             << "Active connections:" << SafeHttpClientGuard::instance().activeConnectionCount();

    // Enhanced error handling
    if (m_tempRequestError)
    {
        qWarning() << "CellframeNodeHttpClient: Request failed with error";
        return std::string(); // Return empty string on error
    }

    if (m_tempResponseData.isEmpty())
    {
        if (m_tempResponseStatus >= 200 && m_tempResponseStatus < 300)
        {
            qWarning() << "CellframeNodeHttpClient: Status OK but response is empty - possible buffer truncation";
        }
        else
        {
            qWarning() << "CellframeNodeHttpClient: Empty response with status:" << m_tempResponseStatus;
        }
        return std::string(); // Return empty string
    }

    // Return response data
    return m_tempResponseData.toStdString();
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

    // SAFETY: Force abort all tracked connections
    qWarning() << "[SafeHttp] Force aborting all operations. Active connections:" 
               << SafeHttpClientGuard::instance().activeConnectionCount();
    SafeHttpClientGuard::instance().forceAbortAll();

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

void CellframeNodeHttpClient::onHttpResponse(const void *data, size_t dataSize, const QMap<QString, QString> &headers, int status)
{
    Q_UNUSED(headers)
    m_tempResponseStatus = status;
    if (data && dataSize > 0)
    {
        m_tempResponseData = QByteArray(static_cast<const char *>(data), dataSize);
    }
    else
    {
        qWarning() << "CellframeNodeHttpClient: Empty response data, status:" << status;
    }
    m_tempRequestCompleted = true;
    
    // Thread-safe access (callback may run in SDK worker thread)
    QEventLoop* loop = m_tempEventLoop.load(std::memory_order_acquire);
    if (loop)
    {
        loop->quit();
    }
}

void CellframeNodeHttpClient::onHttpError(int errorCode, const QString &errorMsg)
{
    qWarning() << "CellframeNodeHttpClient: HTTP error:" << errorCode << errorMsg;
    m_tempErrorCode = errorCode;
    m_tempErrorMsg = errorMsg;
    m_tempRequestError = true;
    m_tempRequestCompleted = true;
    
    QEventLoop* loop = m_tempEventLoop.load(std::memory_order_acquire);
    if (loop)
    {
        loop->quit();
    }
}

void CellframeNodeHttpClient::onTimeout()
{
    if (!m_tempRequestCompleted)
    {
        qWarning() << "CellframeNodeHttpClient: Request timeout after" << (SAFE_HTTP_TIMEOUT_MS / 1000) << "seconds";
        qWarning() << "[SafeHttp] Connection diagnostics:\n" 
                   << SafeHttpClientGuard::instance().getDiagnostics();
        
        m_tempRequestError = true;
        m_tempRequestCompleted = true;
        
        QEventLoop* loop = m_tempEventLoop.load(std::memory_order_acquire);
        if (loop)
        {
            loop->quit();
        }
    }
}

void CellframeNodeHttpClient::onShutdownCheck()
{
    bool externalShutdown = (s_externalShutdownChecker && s_externalShutdownChecker());
    if ((s_shuttingDown || externalShutdown) && !m_tempRequestCompleted)
    {
        qWarning() << "CellframeNodeHttpClient: Aborting request due to application shutdown";
        m_tempRequestError = true;
        m_tempRequestCompleted = true;
        
        QEventLoop* loop = m_tempEventLoop.load(std::memory_order_acquire);
        if (loop)
        {
            loop->quit();
        }
    }
}
