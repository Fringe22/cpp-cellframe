#include "HttpClient.h"
#include <QDebug>
#include <QThread>
#include <QMutexLocker>
#include <QFileInfo>
#include <QDir>
#include <QTimer>
#include <QDateTime>

#include <QRegularExpression>
#include <memory>
#include <time.h>

HttpClient::HttpClient(QObject *parent)
    : QObject(parent), m_host(""), m_port(0), m_autoRedirect(true)
{
}

HttpClient::HttpClient(const QString &host, quint16 port, QObject *parent)
    : QObject(parent), m_autoRedirect(true)
{
    // Validate and set host
    if (isValidHost(host))
    {
        m_host = host;
    }
    else
    {
        qWarning() << "HttpClient: Invalid host provided:" << host;
        m_host = "";
    }

    // Validate and set port
    if (port > 0 && port <= 65535)
    {
        m_port = port;
    }
    else
    {
        qWarning() << "HttpClient: Invalid port provided:" << port;
        m_port = 0;
    }
}

HttpClient::~HttpClient()
{
    // No need to do anything, SDK will clean up resources
}

void HttpClient::Get(const QString &path,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    Get(path, QMap<QString, QString>(), responseCallback, nullptr, errorCallback);
}

void HttpClient::Get(const QString &path,
                     const QMap<QString, QString> &headers,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    auto emptyProgressCallback = [](const void*, size_t, size_t) {};
    Get(path, headers, responseCallback, emptyProgressCallback, errorCallback);
}

void HttpClient::Get(const QString &path,
                     const QMap<QString, QString> &headers,
                     ResponseCallback responseCallback,
                     ProgressCallback progressCallback,
                     ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, progressCallback, errorCallback);
}

void HttpClient::Head(const QString &path,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    qDebug() << "[HEAD_CHECK] HttpClient: Head() called with path:" << path;
    Head(path, QMap<QString, QString>(), responseCallback, errorCallback);
}

void HttpClient::Head(const QString &path,
                      const QMap<QString, QString> &headers,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    qDebug() << "[HEAD_CHECK] HttpClient: Head() with headers - Path:" << path 
             << "Host:" << m_host << "Port:" << m_port;
    qDebug() << "[HEAD_CHECK] HttpClient: Calling sendRequestThreadSafe with method=HEAD";
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("HEAD", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::downloadFile(const QString &path,
                              const QString &filePath,
                              const QMap<QString, QString> &headers,
                              SimpleProgressCallback progressCallback,
                              ErrorCallback errorCallback,
                              bool append)
{
    // Create directory if it doesn't exist
    QFileInfo fileInfo(filePath);
    QDir dir = fileInfo.absoluteDir();
    if (!dir.exists())
    {
        dir.mkpath(".");
    }

    // Create file object
    QFile *file = new QFile(filePath);
    QIODevice::OpenMode openMode = append ? (QIODevice::WriteOnly | QIODevice::Append)
                                          : QIODevice::WriteOnly;

    if (!file->open(openMode))
    {
        QString errorMsg = QString("Failed to open file for writing: %1").arg(file->errorString());
        if (errorCallback)
        {
            errorCallback(-1, errorMsg);
        }
        delete file;
        return;
    }

    qint64 existingSize = append ? file->size() : 0;
    auto filePtr = std::shared_ptr<QFile>(file);
    auto totalDownloaded = std::make_shared<size_t>(existingSize);

    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          // Response callback
                          [filePtr, progressCallback, totalDownloaded](const void *response, size_t responseSize, const QMap<QString, QString> & /*headers*/, int statusCode)
                          {
            if (statusCode == 200 && response && responseSize > 0) {
                qint64 written = filePtr->write(static_cast<const char*>(response), responseSize);
                if (written == static_cast<qint64>(responseSize)) {
                    *totalDownloaded += responseSize;
                    filePtr->close();
                    
                    if (progressCallback) {
                        progressCallback(*totalDownloaded, *totalDownloaded);
                    }
                }
            } },
                          // Progress callback
                          [filePtr, progressCallback, totalDownloaded](const void *data, size_t chunkSize, size_t totalSize)
                          {
            // Write chunk to file
            if (data && chunkSize > 0) {
                qint64 written = filePtr->write(static_cast<const char*>(data), chunkSize);
                if (written == static_cast<qint64>(chunkSize)) {
                    filePtr->flush();
                    *totalDownloaded += chunkSize;
                }
            }

            // Call user callback
            if (progressCallback) {
                progressCallback(*totalDownloaded, totalSize);
            } },
                          // Error callback
                          [filePtr, errorCallback](int errCode, const QString &errorMsg)
                          {
            filePtr->close();
            if (errorCallback) {
                errorCallback(errCode, errorMsg);
            } });
}

void HttpClient::Post(const QString &path,
                      const QByteArray &data,
                      const QString &contentType,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    Post(path, data, contentType, QMap<QString, QString>(), responseCallback, errorCallback);
}

void HttpClient::Post(const QString &path,
                      const QByteArray &data,
                      const QString &contentType,
                      const QMap<QString, QString> &headers,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("POST", path, data.constData(), data.size(), contentType, headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::Put(const QString &path,
                     const QByteArray &data,
                     const QString &contentType,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    QString headersStr;
    sendRequestThreadSafe("PUT", path, data.constData(), data.size(), contentType, headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::Delete(const QString &path,
                        ResponseCallback responseCallback,
                        ErrorCallback errorCallback)
{
    QString headersStr;
    sendRequestThreadSafe("DELETE", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::setHost(const QString &host)
{
    QMutexLocker locker(&m_mutex);
    m_host = host;
}

void HttpClient::setPort(quint16 port)
{
    QMutexLocker locker(&m_mutex);
    m_port = port;
}

void HttpClient::setAutoRedirect(bool enable)
{
    QMutexLocker locker(&m_mutex);
    m_autoRedirect = enable;
}

QString HttpClient::headersToString(const QMap<QString, QString> &headers)
{
    QString result;
    QMapIterator<QString, QString> i(headers);
    while (i.hasNext())
    {
        i.next();
        result += i.key() + ": " + i.value() + "\r\n";
    }
    return result;
}

void HttpClient::sendRequestThreadSafe(const QString &method,
                                       const QString &path,
                                       const void *data,
                                       size_t dataSize,
                                       const QString &contentType,
                                       const QString &headers,
                                       ResponseCallback responseCallback,
                                       ProgressCallback progressCallback,
                                       ErrorCallback errorCallback)
{
    // Thread-safe access to member variables
    QString host;
    quint16 port;

    {
        QMutexLocker locker(&m_mutex);
        host = m_host;
        port = m_port;
    }

    if (host.isEmpty() || port == 0 || !isValidHost(host) || port > 65535)
    {
        qWarning() << "HttpClient: Invalid host or port configuration";
        if (errorCallback)
        {
            errorCallback(-1, "Invalid host or port configuration");
        }
        return;
    }

    // Create context for callbacks
    CallbackContext *context = new CallbackContext();
    context->responseCallback = responseCallback;
    context->progressCallback = progressCallback;
    context->errorCallback = errorCallback;
    context->client = this;

    // Get redirect settings in thread-safe way
    bool autoRedirect;
    {
        QMutexLocker redirectLocker(&m_mutex);
        autoRedirect = m_autoRedirect;
    }

    // Choose appropriate request function based on features needed
    if (progressCallback)
    {
        // Use async API with progress callback (enables streaming)
        dap_client_http_request_async(
            nullptr,                                                               // Worker thread (null = auto select)
            qPrintable(host),                                                      // Host
            port,                                                                  // Port
            qPrintable(method),                                                    // HTTP method
            qPrintable(contentType),                                               // Content type
            qPrintable(path),                                                      // Path
            data,                                                                  // Data (can be nullptr)
            dataSize,                                                              // Data size
            nullptr,                                                               // Cookie (not used)
            HttpClient::staticResponseCallbackFull,                                // Full response callback
            HttpClient::staticErrorCallback,                                       // Error callback
            nullptr,                                                               // Started callback (we emit signal instead)
            HttpClient::staticProgressCallback,                                    // Progress callback
            context,                                                               // Callback context
            headers.isEmpty() ? nullptr : const_cast<char *>(qPrintable(headers)), // Headers
            autoRedirect                                                           // Follow redirects automatically
        );
    }
    else
    {
        // Use simple API for basic requests (no streaming)
        dap_client_http_request_simple_async(
            nullptr,                                                               // Worker thread (null = auto select)
            qPrintable(host),                                                      // Host
            port,                                                                  // Port
            qPrintable(method),                                                    // HTTP method
            qPrintable(contentType),                                               // Content type
            qPrintable(path),                                                      // Path
            data,                                                                  // Data (can be nullptr)
            dataSize,                                                              // Data size
            nullptr,                                                               // Cookie (not used)
            HttpClient::staticResponseCallbackFull,                                // Response callback
            HttpClient::staticErrorCallback,                                       // Error callback
            context,                                                               // Callback context
            headers.isEmpty() ? nullptr : const_cast<char *>(qPrintable(headers)), // Headers
            autoRedirect                                                           // Follow redirects automatically
        );
    }
}

void HttpClient::staticResponseCallbackFull(void *response,
                                            size_t responseSize,
                                            dap_http_header_t *headers,
                                            void *obj,
                                            http_status_code_t statusCode)
{
    CallbackContext *context = static_cast<CallbackContext *>(obj);
    if (!context)
        return;

    // Parse headers into QMap
    QMap<QString, QString> headerMap;
    if (headers)
    {
        struct dap_http_header *currentHeader = headers;
        while (currentHeader)
        {
            if (currentHeader->name && currentHeader->value)
            {
                QString headerName = QString::fromUtf8(currentHeader->name, currentHeader->namesz);
                QString headerValue = QString::fromUtf8(currentHeader->value, currentHeader->valuesz);
                headerMap[headerName] = headerValue;
            }
            currentHeader = currentHeader->next;
        }
    }

    // Call user response callback with headers
    if (context->responseCallback)
    {
        context->responseCallback(response, responseSize, headerMap, statusCode);
    }

    // Clean up context
    delete context;
}

void HttpClient::staticProgressCallback(void *data, size_t chunkSize, size_t totalSize, void *obj)
{
    CallbackContext *context = static_cast<CallbackContext *>(obj);
    if (!context)
        return;

    // Update total downloaded counter
    context->totalDownloaded += chunkSize;

    // Call user progress callback with streaming data
    if (context->progressCallback)
    {
        context->progressCallback(data, chunkSize, totalSize);
    }

    // DO NOT delete context here - it will be deleted in response or error callback
}

void HttpClient::staticErrorCallback(int errCode, void *obj)
{
    CallbackContext *context = static_cast<CallbackContext *>(obj);
    if (!context)
        return;

    if (context->errorCallback)
    {
        // Convert error code to message
        QString errorMsg = QString("HTTP error code: %1").arg(errCode);

        // Try to get more descriptive error message
        switch (errCode)
        {
        case -1:
            errorMsg = "Connection failed";
            break;
        case -2:
            errorMsg = "Timeout";
            break;
        case -3:
            errorMsg = "SSL error";
            break;
        case -4:
            errorMsg = "DNS resolution failed";
            break;
        case -5:
            errorMsg = "Invalid response";
            break;
        case -6:
            errorMsg = "Remote server disconnected before sending all data";
            break;
        case -7:
            errorMsg = "Remote server replied only with headers";
            break;
        case -8:
            errorMsg = "Remote server disconnected without reply";
            break;
        default:
            if (errCode > 0)
            {
                char errBuf[256] = {0};
                strerror_r(errCode, errBuf, sizeof(errBuf));
                errorMsg = QString("System error (%1): %2").arg(errCode).arg(errBuf);
            }
            break;
        }

        // Call user callback function directly
        context->errorCallback(errCode, errorMsg);

        // Clean up context after error
        delete context;
    }
    else
    {
        // Clean up context if no callback
        delete context;
    }
}

bool HttpClient::isValidHost(const QString &host) const
{
    if (host.isEmpty())
    {
        return false;
    }

    // Check for HTTP header injection characters
    if (host.contains(QRegularExpression("[\\r\\n\\x00-\\x1F\\x7F]")))
    {
        return false;
    }

    // Check for basic invalid characters
    if (host.contains(QRegularExpression("[<>\"'\\s]")))
    {
        return false;
    }

    // Basic IP address pattern check (IPv4 only for simplicity)
    QRegularExpression ipRegex("^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$");
    if (ipRegex.match(host).hasMatch())
    {
        return true; // Valid IPv4 address
    }

    // Validate as domain name (basic RFC check)
    QRegularExpression domainRegex("^[a-zA-Z0-9]([a-zA-Z0-9\\-]{0,61}[a-zA-Z0-9])?(\\.[a-zA-Z0-9]([a-zA-Z0-9\\-]{0,61}[a-zA-Z0-9])?)*$");
    if (!domainRegex.match(host).hasMatch())
    {
        return false;
    }

    // Check for invalid domain patterns
    if (host.contains("..") || host.startsWith(".") || host.endsWith(".") ||
        host.startsWith("-") || host.endsWith("-"))
    {
        return false;
    }

    return true;
}
