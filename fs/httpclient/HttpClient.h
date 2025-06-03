#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QMap>
#include <QMutex>
#include <QThread>
#include <functional>

#ifndef DAP_CLIENT_HTTP_MOCK
// Include DAP SDK headers when not mocking
extern "C"
{
#include "dap_client_http.h"
#include "dap_http_header.h"
}
#else
// Define minimal types needed for mocks
typedef void (*dap_client_http_callback_data_t)(void *, size_t, void *, int);
typedef void (*dap_client_http_callback_full_t)(void *, size_t, struct dap_http_header *, void *, int);
typedef void (*dap_client_http_callback_error_t)(int, void *);
typedef void (*dap_client_http_callback_progress_t)(size_t, size_t, void *);
typedef int http_status_code_t;
struct dap_http_header {
    char name[256];
    char value[1024];
    size_t namesz, valuesz;
    struct dap_http_header *next, *prev;
};
#endif

/**
 * @brief HttpClient class - Qt wrapper for dap-sdk HTTP client
 * Replaces httplib functionality in the cellframe-wallet project
 * Now supports: headers in callbacks, redirects, streaming, thread safety, pagination
 */
class HttpClient : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief Response callback function type (simple version without headers)
     * @param data Pointer to response data
     * @param dataSize Size of response data
     * @param statusCode HTTP status code
     */
    using ResponseCallback = std::function<void(const void *data, size_t dataSize, int statusCode)>;

    /**
     * @brief Full response callback function type with headers support
     * @param data Pointer to response data
     * @param dataSize Size of response data
     * @param headers HTTP response headers (for redirect handling)
     * @param statusCode HTTP status code
     */
    using ResponseCallbackWithHeaders = std::function<void(const void *data, size_t dataSize, 
                                                          const QMap<QString, QString> &headers, 
                                                          int statusCode)>;

    /**
     * @brief Progress callback for file downloads and streaming
     * @param downloaded Number of bytes downloaded
     * @param total Total bytes to download (0 if unknown)
     */
    using ProgressCallback = std::function<void(size_t downloaded, size_t total)>;

    /**
     * @brief Stream callback for large data processing
     * @param chunk Data chunk
     * @param chunkSize Size of chunk
     * @param isLast True if this is the last chunk
     */
    using StreamCallback = std::function<void(const void *chunk, size_t chunkSize, bool isLast)>;

    /**
     * @brief Error callback function type
     * @param errorCode Error code
     * @param errorMsg Error message
     */
    using ErrorCallback = std::function<void(int errorCode, const QString &errorMsg)>;

    /**
     * @brief Default constructor
     * @param parent Parent object
     */
    explicit HttpClient(QObject *parent = nullptr);

    /**
     * @brief Constructor with host and port
     * @param host Server host
     * @param port Server port
     * @param parent Parent object
     */
    HttpClient(const QString &host, quint16 port, QObject *parent = nullptr);

    /**
     * @brief Destructor
     */
    virtual ~HttpClient();

    /**
     * @brief GET request (simple version)
     * @param path Request path
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Get(const QString &path,
             ResponseCallback responseCallback,
             ErrorCallback errorCallback = nullptr);

    /**
     * @brief GET request with custom headers
     * @param path Request path
     * @param headers Request headers
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Get(const QString &path,
             const QMap<QString, QString> &headers,
             ResponseCallback responseCallback,
             ErrorCallback errorCallback = nullptr);

    /**
     * @brief GET request with full headers support (for redirects)
     * @param path Request path
     * @param headers Request headers
     * @param responseCallback Response callback with headers
     * @param errorCallback Error callback function
     */
    void GetWithHeaders(const QString &path,
                        const QMap<QString, QString> &headers,
                        ResponseCallbackWithHeaders responseCallback,
                        ErrorCallback errorCallback = nullptr);

    /**
     * @brief GET request for file download with progress
     * @param path Request path
     * @param headers Request headers
     * @param responseCallback Response callback function
     * @param progressCallback Progress callback function
     * @param errorCallback Error callback function
     */
    void GetFile(const QString &path,
                 const QMap<QString, QString> &headers,
                 ResponseCallback responseCallback,
                 ProgressCallback progressCallback = nullptr,
                 ErrorCallback errorCallback = nullptr);

    /**
     * @brief GET request with streaming support for large files
     * @param path Request path
     * @param headers Request headers
     * @param streamCallback Stream callback for data chunks
     * @param progressCallback Progress callback function
     * @param errorCallback Error callback function
     */
    void GetStream(const QString &path,
                   const QMap<QString, QString> &headers,
                   StreamCallback streamCallback,
                   ProgressCallback progressCallback = nullptr,
                   ErrorCallback errorCallback = nullptr);

    /**
     * @brief POST request (simple version)
     * @param path Request path
     * @param data Data to send
     * @param contentType Content type
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Post(const QString &path,
              const QByteArray &data,
              const QString &contentType,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    /**
     * @brief POST request with custom headers
     * @param path Request path
     * @param data Data to send
     * @param contentType Content type
     * @param headers Request headers
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Post(const QString &path,
              const QByteArray &data,
              const QString &contentType,
              const QMap<QString, QString> &headers,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    /**
     * @brief POST request with full headers support
     * @param path Request path
     * @param data Data to send
     * @param contentType Content type
     * @param headers Request headers
     * @param responseCallback Response callback with headers
     * @param errorCallback Error callback function
     */
    void PostWithHeaders(const QString &path,
                         const QByteArray &data,
                         const QString &contentType,
                         const QMap<QString, QString> &headers,
                         ResponseCallbackWithHeaders responseCallback,
                         ErrorCallback errorCallback = nullptr);

    /**
     * @brief PUT request
     * @param path Request path
     * @param data Data to send
     * @param contentType Content type
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Put(const QString &path,
             const QByteArray &data,
             const QString &contentType,
             ResponseCallback responseCallback,
             ErrorCallback errorCallback = nullptr);

    /**
     * @brief DELETE request
     * @param path Request path
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Delete(const QString &path,
                ResponseCallback responseCallback,
                ErrorCallback errorCallback = nullptr);

    /**
     * @brief Set host
     * @param host Host
     */
    void setHost(const QString &host);

    /**
     * @brief Set port
     * @param port Port number
     */
    void setPort(quint16 port);

    /**
     * @brief Set connection timeout
     * @param timeoutMs Timeout in milliseconds
     */
    void setConnectTimeout(int timeoutMs);

    /**
     * @brief Enable/disable SSL
     * @param enable True to enable SSL
     */
    void setSSL(bool enable);

    /**
     * @brief Set maximum response buffer size (for pagination)
     * @param maxSize Maximum buffer size in bytes
     */
    void setMaxResponseSize(size_t maxSize);

    /**
     * @brief Enable/disable automatic redirect following
     * @param enable True to enable auto redirects
     * @param maxRedirects Maximum number of redirects to follow
     */
    void setAutoRedirect(bool enable, int maxRedirects = 5);

    /**
     * @brief Get current host
     * @return Host
     */
    QString host() const { return m_host; }

    /**
     * @brief Get current port
     * @return Port
     */
    quint16 port() const { return m_port; }

    /**
     * @brief Check if SSL is enabled
     * @return True if SSL is enabled
     */
    bool isSSLEnabled() const { return m_sslEnabled; }

signals:
    /**
     * @brief Signal emitted when request starts
     * @param path Request path
     */
    void requestStarted(const QString &path);

    /**
     * @brief Signal emitted for download progress
     * @param downloaded Bytes downloaded
     * @param total Total bytes
     */
    void downloadProgress(qint64 downloaded, qint64 total);

    /**
     * @brief Signal emitted when redirect occurs
     * @param originalUrl Original URL
     * @param newUrl New URL after redirect
     */
    void redirected(const QString &originalUrl, const QString &newUrl);

private:
    /**
     * @brief Convert headers to string
     * @param headers Headers map
     * @return Headers string
     */
    QString headersToString(const QMap<QString, QString> &headers);

    /**
     * @brief Convert dap_http_header to QMap
     * @param headers DAP headers
     * @return Qt headers map
     */
    QMap<QString, QString> headersFromDAP(dap_http_header_t *headers);

    /**
     * @brief Thread-safe helper function to send request
     * @param method HTTP method
     * @param path Path
     * @param data Data (can be nullptr)
     * @param dataSize Data size
     * @param contentType Content type
     * @param headers Headers
     * @param responseCallback Simple response callback
     * @param responseCallbackWithHeaders Full response callback with headers
     * @param progressCallback Progress callback
     * @param streamCallback Stream callback
     * @param errorCallback Error callback
     */
    void sendRequestThreadSafe(const QString &method,
                              const QString &path,
                              const void *data,
                              size_t dataSize,
                              const QString &contentType,
                              const QString &headers,
                              ResponseCallback responseCallback,
                              ResponseCallbackWithHeaders responseCallbackWithHeaders,
                              ProgressCallback progressCallback,
                              StreamCallback streamCallback,
                              ErrorCallback errorCallback);

    /**
     * @brief Static callback method for dap-sdk full response (with headers)
     * @param response Pointer to response data
     * @param responseSize Response data size
     * @param headers Response headers
     * @param obj User pointer
     * @param statusCode HTTP status code
     */
    static void staticResponseCallbackFull(void *response,
                                          size_t responseSize,
                                          dap_http_header_t *headers,
                                          void *obj,
                                          http_status_code_t statusCode);

    /**
     * @brief Static callback method for progress updates
     * @param downloaded Downloaded bytes
     * @param total Total bytes
     * @param obj User pointer
     */
    static void staticProgressCallback(size_t downloaded, size_t total, void *obj);

    /**
     * @brief Static callback method for dap-sdk errors
     * @param errCode Error code
     * @param obj User pointer
     */
    static void staticErrorCallback(int errCode, void *obj);

    // Context structure for thread-safe callbacks
    struct CallbackContext
    {
        ResponseCallback responseCallback;
        ResponseCallbackWithHeaders responseCallbackWithHeaders;
        ProgressCallback progressCallback;
        StreamCallback streamCallback;
        ErrorCallback errorCallback;
        HttpClient *client;
        QString originalPath;
        size_t maxResponseSize;
        bool autoRedirect;
        int maxRedirects;
        int currentRedirects;
        
        // Streaming support
        QByteArray streamBuffer;
        bool isStreaming;
        
        // Thread safety
        QMutex *mutex;
        
        CallbackContext() : client(nullptr), maxResponseSize(0), autoRedirect(false), 
                           maxRedirects(5), currentRedirects(0), isStreaming(false), mutex(nullptr) {}
        ~CallbackContext() { delete mutex; }
    };

    QString m_host;
    quint16 m_port;
    int m_connectTimeoutMs;
    bool m_sslEnabled;
    size_t m_maxResponseSize;
    bool m_autoRedirect;
    int m_maxRedirects;
    
    // Thread safety
    mutable QMutex m_mutex;
};