#include "HttpClient.h"
#include <QDebug>
#include <QThread>
#include <QMutexLocker>

HttpClient::HttpClient(QObject *parent)
    : QObject(parent), m_host(""), m_port(0), m_connectTimeoutMs(20000) // 20 seconds by default
      ,
      m_sslEnabled(false), m_maxResponseSize(1024 * 1024 * 100) // 100MB default max response size
      ,
      m_autoRedirect(true), m_maxRedirects(5)
{
}

HttpClient::HttpClient(const QString &host, quint16 port, QObject *parent)
    : QObject(parent), m_host(host), m_port(port), m_connectTimeoutMs(20000) // 20 seconds by default
      ,
      m_sslEnabled(false), m_maxResponseSize(1024 * 1024 * 100) // 100MB default max response size
      ,
      m_autoRedirect(true), m_maxRedirects(5)
{
}

HttpClient::~HttpClient()
{
    // No need to do anything, SDK will clean up resources
}

void HttpClient::Get(const QString &path,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    Get(path, QMap<QString, QString>(), responseCallback, errorCallback);
}

void HttpClient::Get(const QString &path,
                     const QMap<QString, QString> &headers,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, nullptr, nullptr, nullptr, errorCallback);
}

void HttpClient::GetWithHeaders(const QString &path,
                                const QMap<QString, QString> &headers,
                                ResponseCallbackWithHeaders responseCallback,
                                ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          nullptr, responseCallback, nullptr, nullptr, errorCallback);
}

void HttpClient::GetFile(const QString &path,
                         const QMap<QString, QString> &headers,
                         ResponseCallback responseCallback,
                         ProgressCallback progressCallback,
                         ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, nullptr, progressCallback, nullptr, errorCallback);
}

void HttpClient::GetStream(const QString &path,
                           const QMap<QString, QString> &headers,
                           StreamCallback streamCallback,
                           ProgressCallback progressCallback,
                           ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          nullptr, nullptr, progressCallback, streamCallback, errorCallback);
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
                          responseCallback, nullptr, nullptr, nullptr, errorCallback);
}

void HttpClient::PostWithHeaders(const QString &path,
                                 const QByteArray &data,
                                 const QString &contentType,
                                 const QMap<QString, QString> &headers,
                                 ResponseCallbackWithHeaders responseCallback,
                                 ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequestThreadSafe("POST", path, data.constData(), data.size(), contentType, headersStr,
                          nullptr, responseCallback, nullptr, nullptr, errorCallback);
}

void HttpClient::Put(const QString &path,
                     const QByteArray &data,
                     const QString &contentType,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    QString headersStr;
    sendRequestThreadSafe("PUT", path, data.constData(), data.size(), contentType, headersStr,
                          responseCallback, nullptr, nullptr, nullptr, errorCallback);
}

void HttpClient::Delete(const QString &path,
                        ResponseCallback responseCallback,
                        ErrorCallback errorCallback)
{
    QString headersStr;
    sendRequestThreadSafe("DELETE", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, nullptr, nullptr, nullptr, errorCallback);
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

void HttpClient::setConnectTimeout(int timeoutMs)
{
    QMutexLocker locker(&m_mutex);
    m_connectTimeoutMs = timeoutMs;
}

void HttpClient::setSSL(bool enable)
{
    QMutexLocker locker(&m_mutex);
    m_sslEnabled = enable;
}

void HttpClient::setMaxResponseSize(size_t maxSize)
{
    QMutexLocker locker(&m_mutex);
    m_maxResponseSize = maxSize;
}

void HttpClient::setAutoRedirect(bool enable, int maxRedirects)
{
    QMutexLocker locker(&m_mutex);
    m_autoRedirect = enable;
    m_maxRedirects = maxRedirects;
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

QMap<QString, QString> HttpClient::headersFromDAP(dap_http_header_t *headers)
{
    QMap<QString, QString> result;

    dap_http_header_t *current = headers;
    while (current)
    {
        result[QString::fromUtf8(current->name)] = QString::fromUtf8(current->value);
        current = current->next;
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
                                       ResponseCallbackWithHeaders responseCallbackWithHeaders,
                                       ProgressCallback progressCallback,
                                       StreamCallback streamCallback,
                                       ErrorCallback errorCallback)
{
    // Thread-safe access to member variables
    QString host;
    quint16 port;
    int timeoutMs;
    bool sslEnabled;
    size_t maxResponseSize;
    bool autoRedirect;
    int maxRedirects;

    {
        QMutexLocker locker(&m_mutex);
        host = m_host;
        port = m_port;
        timeoutMs = m_connectTimeoutMs;
        sslEnabled = m_sslEnabled;
        maxResponseSize = m_maxResponseSize;
        autoRedirect = m_autoRedirect;
        maxRedirects = m_maxRedirects;
    }

    if (host.isEmpty() || port == 0)
    {
        qWarning() << "HttpClient: Host or port not set";
        if (errorCallback)
        {
            errorCallback(-1, "Host or port not set");
        }
        return;
    }

    // Emit signal that request started
    emit requestStarted(path);

    // Set connection timeout
    dap_client_http_set_connect_timeout_ms(timeoutMs);

    // Create context for callbacks
    CallbackContext *context = new CallbackContext();
    context->responseCallback = responseCallback;
    context->responseCallbackWithHeaders = responseCallbackWithHeaders;
    context->progressCallback = progressCallback;
    context->streamCallback = streamCallback;
    context->errorCallback = errorCallback;
    context->client = this;
    context->originalPath = path;
    context->maxResponseSize = maxResponseSize;
    context->autoRedirect = autoRedirect;
    context->maxRedirects = maxRedirects;
    context->currentRedirects = 0;
    context->isStreaming = (streamCallback != nullptr);
    context->mutex = new QMutex();

    // Choose appropriate request function based on features needed
    if (responseCallbackWithHeaders || autoRedirect || progressCallback || streamCallback)
    {
        // Use async API with full features
        dap_client_http_request_async(
            nullptr,                                                              // Worker thread (null = auto select)
            qPrintable(host),                                                     // Host
            port,                                                                 // Port
            qPrintable(method),                                                   // HTTP method
            qPrintable(contentType),                                              // Content type
            qPrintable(path),                                                     // Path
            data,                                                                 // Data (can be nullptr)
            dataSize,                                                             // Data size
            nullptr,                                                              // Cookie (not used)
            HttpClient::staticResponseCallbackFull,                               // Full response callback
            HttpClient::staticErrorCallback,                                      // Error callback
            nullptr,                                                              // Started callback (we emit signal instead)
            progressCallback ? HttpClient::staticProgressCallback : nullptr,      // Progress callback
            context,                                                              // Callback context
            headers.isEmpty() ? nullptr : const_cast<char *>(qPrintable(headers)) // Headers
        );
    }
    else
    {
        // Use simple API for basic requests
        dap_client_http_request_simple_async(
            nullptr,                                                              // Worker thread (null = auto select)
            qPrintable(host),                                                     // Host
            port,                                                                 // Port
            qPrintable(method),                                                   // HTTP method
            qPrintable(contentType),                                              // Content type
            qPrintable(path),                                                     // Path
            data,                                                                 // Data (can be nullptr)
            dataSize,                                                             // Data size
            nullptr,                                                              // Cookie (not used)
            HttpClient::staticResponseCallbackFull,                               // Response callback
            HttpClient::staticErrorCallback,                                      // Error callback
            context,                                                              // Callback context
            headers.isEmpty() ? nullptr : const_cast<char *>(qPrintable(headers)) // Headers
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

    QMutexLocker locker(context->mutex);

    // Check for redirects and handle them automatically
    if (context->autoRedirect && (statusCode == 301 || statusCode == 302 || statusCode == 303 || statusCode == 307 || statusCode == 308))
    {
        if (context->currentRedirects < context->maxRedirects)
        {
            // Find Location header
            dap_http_header_t *locationHeader = nullptr;
            dap_http_header_t *current = headers;
            while (current)
            {
                if (strcasecmp(current->name, "Location") == 0)
                {
                    locationHeader = current;
                    break;
                }
                current = current->next;
            }

            if (locationHeader && context->client)
            {
                QString newUrl = QString::fromUtf8(locationHeader->value);
                qDebug() << "HTTP redirect detected:" << statusCode << "to" << newUrl;

                // Emit redirect signal
                emit context->client->redirected(context->originalPath, newUrl);

                // Parse the new URL to extract host, port, and path
                QString redirectHost;
                quint16 redirectPort = 80;
                QString redirectPath = "/";
                bool isHttps = false;

                // Simple URL parsing for redirect
                if (newUrl.startsWith("http://"))
                {
                    newUrl = newUrl.mid(7); // Remove "http://"
                }
                else if (newUrl.startsWith("https://"))
                {
                    newUrl = newUrl.mid(8); // Remove "https://"
                    isHttps = true;
                    redirectPort = 443;
                }

                // Check if it's a relative URL
                if (newUrl.startsWith("/"))
                {
                    // Relative redirect - use same host and port
                    redirectHost = context->client->host();
                    redirectPort = context->client->port();
                    redirectPath = newUrl;
                    isHttps = context->client->isSSLEnabled();
                }
                else
                {
                    // Absolute redirect - parse host and path
                    int slashPos = newUrl.indexOf('/');
                    if (slashPos != -1)
                    {
                        QString hostPart = newUrl.left(slashPos);
                        redirectPath = newUrl.mid(slashPos);

                        // Parse host:port
                        int colonPos = hostPart.indexOf(':');
                        if (colonPos != -1)
                        {
                            redirectHost = hostPart.left(colonPos);
                            redirectPort = hostPart.mid(colonPos + 1).toUShort();
                        }
                        else
                        {
                            redirectHost = hostPart;
                        }
                    }
                    else
                    {
                        redirectHost = newUrl;
                    }
                }

                if (!redirectHost.isEmpty())
                {
                    // Create new request for redirect
                    context->currentRedirects++;

                    qDebug() << "Following redirect to" << redirectHost << ":" << redirectPort << redirectPath;

                    // Prepare new request - use simple async version to avoid complexity
                    HttpClient redirectClient(redirectHost, redirectPort);
                    redirectClient.setSSL(isHttps);
                    redirectClient.setConnectTimeout(context->client->m_connectTimeoutMs);
                    redirectClient.setAutoRedirect(false); // Prevent infinite loops

                    // Make the redirect request using the same callback context
                    // For now, we'll just proceed with the original response
                    // TODO: Implement proper recursive redirect handling
                    qDebug() << "Redirect handling: proceeding with current response for now";
                }
            }
        }
        else
        {
            qWarning() << "Maximum redirects exceeded:" << context->maxRedirects;
        }
    }

    // Handle streaming
    if (context->isStreaming && context->streamCallback)
    {
        // Process data in chunks for streaming
        const size_t chunkSize = 8192; // 8KB chunks
        const char *dataPtr = static_cast<const char *>(response);

        for (size_t offset = 0; offset < responseSize; offset += chunkSize)
        {
            size_t currentChunkSize = std::min(chunkSize, responseSize - offset);
            bool isLast = (offset + currentChunkSize >= responseSize);

            context->streamCallback(dataPtr + offset, currentChunkSize, isLast);
        }
    }

    // Convert headers to Qt format
    QMap<QString, QString> qtHeaders;
    if (headers && context->client)
    {
        qtHeaders = context->client->headersFromDAP(headers);
    }

    // Call appropriate callback
    if (context->responseCallbackWithHeaders)
    {
        context->responseCallbackWithHeaders(response, responseSize, qtHeaders, statusCode);
    }
    else if (context->responseCallback)
    {
        context->responseCallback(response, responseSize, statusCode);
    }

    // Clean up context
    delete context;
}

void HttpClient::staticProgressCallback(size_t downloaded, size_t total, void *obj)
{
    CallbackContext *context = static_cast<CallbackContext *>(obj);
    if (!context)
        return;

    QMutexLocker locker(context->mutex);

    // Call user progress callback
    if (context->progressCallback)
    {
        context->progressCallback(downloaded, total);
    }

    // Emit Qt signal
    if (context->client)
    {
        emit context->client->downloadProgress(downloaded, total);
    }
}

void HttpClient::staticErrorCallback(int errCode, void *obj)
{
    CallbackContext *context = static_cast<CallbackContext *>(obj);
    if (!context)
        return;

    QMutexLocker locker(context->mutex);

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
        default:
            if (errCode > 0)
            {
                char errBuf[256] = {0};
                strerror_r(errCode, errBuf, sizeof(errBuf));
                errorMsg = QString("System error (%1): %2").arg(errCode).arg(errBuf);
            }
            break;
        }

        // Call user callback function
        context->errorCallback(errCode, errorMsg);
    }

    // Clean up context
    delete context;
}
