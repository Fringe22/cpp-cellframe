#include "HttpClient.h"
#include <QDebug>

HttpClient::HttpClient(QObject *parent)
    : QObject(parent)
    , m_host("")
    , m_port(0)
    , m_connectTimeoutMs(20000)  // 20 seconds by default
{
}

HttpClient::HttpClient(const QString& host, quint16 port, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_port(port)
    , m_connectTimeoutMs(20000)  // 20 seconds by default
{
}

HttpClient::~HttpClient()
{
    // No need to do anything, SDK will clean up resources
}

void HttpClient::Get(const QString& path, 
                   ResponseCallback responseCallback, 
                   ErrorCallback errorCallback)
{
    Get(path, QMap<QString, QString>(), responseCallback, errorCallback);
}

void HttpClient::Get(const QString& path, 
                   const QMap<QString, QString>& headers,
                   ResponseCallback responseCallback, 
                   ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequest("GET", path, nullptr, 0, "text/plain", headersStr, responseCallback, errorCallback);
}

void HttpClient::Post(const QString& path, 
                    const QByteArray& data, 
                    const QString& contentType,
                    ResponseCallback responseCallback, 
                    ErrorCallback errorCallback)
{
    Post(path, data, contentType, QMap<QString, QString>(), responseCallback, errorCallback);
}

void HttpClient::Post(const QString& path, 
                    const QByteArray& data, 
                    const QString& contentType,
                    const QMap<QString, QString>& headers,
                    ResponseCallback responseCallback, 
                    ErrorCallback errorCallback)
{
    QString headersStr = headersToString(headers);
    sendRequest("POST", path, data.constData(), data.size(), contentType, headersStr, responseCallback, errorCallback);
}

void HttpClient::Put(const QString& path, 
                   const QByteArray& data, 
                   const QString& contentType,
                   ResponseCallback responseCallback, 
                   ErrorCallback errorCallback)
{
    QString headersStr;
    sendRequest("PUT", path, data.constData(), data.size(), contentType, headersStr, responseCallback, errorCallback);
}

void HttpClient::Delete(const QString& path, 
                      ResponseCallback responseCallback, 
                      ErrorCallback errorCallback)
{
    QString headersStr;
    sendRequest("DELETE", path, nullptr, 0, "text/plain", headersStr, responseCallback, errorCallback);
}

void HttpClient::setHost(const QString& host)
{
    m_host = host;
}

void HttpClient::setPort(quint16 port)
{
    m_port = port;
}

void HttpClient::setConnectTimeout(int timeoutMs)
{
    m_connectTimeoutMs = timeoutMs;
}

QString HttpClient::headersToString(const QMap<QString, QString>& headers)
{
    QString result;
    QMapIterator<QString, QString> i(headers);
    while (i.hasNext()) {
        i.next();
        result += i.key() + ": " + i.value() + "\r\n";
    }
    return result;
}

void HttpClient::sendRequest(const QString& method, 
                           const QString& path, 
                           const void* data, 
                           size_t dataSize, 
                           const QString& contentType,
                           const QString& headers,
                           ResponseCallback responseCallback, 
                           ErrorCallback errorCallback)
{
    if (m_host.isEmpty() || m_port == 0) {
        qWarning() << "HttpClient: Host or port not set";
        if (errorCallback) {
            errorCallback(-1, "Host or port not set");
        }
        return;
    }

    // Set connection timeout
    dap_client_http_set_connect_timeout_ms(m_connectTimeoutMs);

    // Create context for callbacks
    CallbackContext* context = new CallbackContext {
        responseCallback,
        errorCallback,
        this
    };

    // Send request via dap-sdk
    dap_client_http_callback_data_t response_cb = 
        [](void* response, size_t response_size, void* obj, http_status_code_t status_code) {
            HttpClient::staticResponseCallback(response, response_size, obj, status_code);
        };
        
    dap_client_http_callback_error_t error_cb =
        [](int err_code, void* obj) {
            HttpClient::staticErrorCallback(err_code, obj);
        };
        
    dap_client_http_request(
        nullptr,                           // Worker thread (null = auto select)
        qPrintable(m_host),                // Host 
        m_port,                            // Port
        qPrintable(method),                // HTTP method
        qPrintable(contentType),           // Content type
        qPrintable(path),                  // Path
        data,                              // Data (can be nullptr)
        dataSize,                          // Data size
        nullptr,                           // Cookie (not used)
        response_cb,                       // Response callback
        error_cb,                          // Error callback
        context,                           // Callback context
        headers.isEmpty() ? nullptr : const_cast<char*>(qPrintable(headers)) // Headers
    );
}

void HttpClient::staticResponseCallback(void* response, 
                                     size_t responseSize, 
                                     void* obj, 
                                     http_status_code_t statusCode)
{
    CallbackContext* context = static_cast<CallbackContext*>(obj);
    if (context && context->responseCallback) {
        // Call user callback function
        context->responseCallback(response, responseSize, statusCode);
    }
    // Free context
    delete context;
}

void HttpClient::staticErrorCallback(int errCode, void* obj)
{
    CallbackContext* context = static_cast<CallbackContext*>(obj);
    if (context && context->errorCallback) {
        // Convert error code to message
        char errBuf[256] = {0};
        strerror_r(errCode, errBuf, sizeof(errBuf));
        QString errorMsg = QString("HTTP error (%1): %2").arg(errCode).arg(errBuf);
        
        // Call user callback function
        context->errorCallback(errCode, errorMsg);
    }
    // Free context
    delete context;
} 