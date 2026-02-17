#include "CellframeNodeHttpClient.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QTimer>
#include <QMutex>
#include <QList>
#include <QPointer>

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
    HttpClient client(host.toStdString(), port);

    // Convert QJsonObject to QByteArray
    QByteArray requestData = QJsonDocument(jsonObject).toJson();

    // Check if request is too large
    if (requestData.size() > 50 * 1024 * 1024)
    { // 50MB limit
        qWarning() << "CellframeNodeHttpClient: Request data is very large:" << requestData.size() << "bytes";
    }

    // Set up event loop to make async request synchronous
    QEventLoop eventLoop;

    // Register event loop for potential forced shutdown
    registerActiveEventLoop(&eventLoop);

    // Store references for callbacks
    m_tempEventLoop = &eventLoop;
    m_tempRequestCompleted = false;
    m_tempRequestError = false;

    // Send POST request
    QPointer<CellframeNodeHttpClient> self(this);
    client.Post(path.toStdString(), requestData.constData(), requestData.size(), "application/json",
        [self](const void *data, size_t dataSize, const std::map<std::string, std::string> &headers, int status)
        {
            if(!self.isNull() && self->m_tempEventLoop)
            {
                self->onHttpResponse(data, dataSize, headers, status);
            }
        },
        [self](int errorCode, const std::string &errorMsg)
        {
            if(!self.isNull() && self->m_tempEventLoop)
            {
                self->onHttpError(errorCode, errorMsg);
            }
        });

    // Add timeout to prevent hanging if SDK fails to call callbacks
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    timeoutTimer.setInterval(90000); // 90 seconds timeout (longer than dap-sdk 60s read timeout)
    connect(&timeoutTimer, &QTimer::timeout, this, &CellframeNodeHttpClient::onTimeout);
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

    // Unregister event loop
    unregisterActiveEventLoop(&eventLoop);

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

void CellframeNodeHttpClient::onHttpResponse(const void *data, size_t dataSize, const std::map<std::string, std::string> &headers, int status)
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
    if (m_tempEventLoop)
    {
        m_tempEventLoop->quit();
    }
}

void CellframeNodeHttpClient::onHttpError(int errorCode, const std::string &errorMsg)
{
    qWarning() << "CellframeNodeHttpClient: HTTP error:" << errorCode << QString::fromStdString(errorMsg);
    m_tempErrorCode = errorCode;
    m_tempErrorMsg = QString::fromStdString(errorMsg);
    m_tempRequestError = true;
    m_tempRequestCompleted = true;
    if (m_tempEventLoop)
    {
        // Use QTimer::singleShot to ensure quit() is called in main thread
        QTimer::singleShot(0, m_tempEventLoop, &QEventLoop::quit);
    }
}

void CellframeNodeHttpClient::onTimeout()
{
    if (!m_tempRequestCompleted)
    {
        qWarning() << "CellframeNodeHttpClient: Request timeout after 90 seconds";
        m_tempRequestError = true;
        m_tempRequestCompleted = true;
        if (m_tempEventLoop)
        {
            m_tempEventLoop->quit();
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
        if (m_tempEventLoop)
        {
            m_tempEventLoop->quit();
        }
    }
}
