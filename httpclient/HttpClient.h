#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QMap>
#include <QMutex>
#include <QThread>
#include <QFile>
#include <functional>

// Include DAP SDK headers
extern "C"
{
#include "dap_client_http.h"
#include "dap_http_header.h"
}

/**
 * @brief HttpClient class - Qt wrapper for dap-sdk HTTP client
 * Replaces httplib functionality in the cellframe-wallet project
 * Now supports: headers in callbacks, redirects, streaming, thread safety, file downloads
 */
class HttpClient : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief Response callback function type with headers
     * @param data Pointer to response data
     * @param dataSize Size of response data
     * @param headers Response headers as QMap (can be empty)
     * @param statusCode HTTP status code
     */
    using ResponseCallback = std::function<void(const void *data, size_t dataSize,
                                                const QMap<QString, QString> &headers, int statusCode)>;

    /**
     * @brief Progress callback for streaming/file downloads
     * @param data Pointer to chunk data (for streaming mode)
     * @param chunkSize Size of current chunk
     * @param totalSize Total size if known (0 if unknown)
     */
    using ProgressCallback = std::function<void(const void *data, size_t chunkSize, size_t totalSize)>;

    /**
     * @brief Simple progress callback (legacy compatibility)
     * @param downloaded Number of bytes downloaded
     * @param total Total bytes to download (0 if unknown)
     */
    using SimpleProgressCallback = std::function<void(size_t downloaded, size_t total)>;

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
     * @brief GET request with progress callback (enables streaming if conditions met)
     * @param path Request path
     * @param headers Request headers
     * @param responseCallback Response callback function
     * @param progressCallback Progress callback function (enables streaming)
     * @param errorCallback Error callback function
     */
    void Get(const QString &path,
             const QMap<QString, QString> &headers,
             ResponseCallback responseCallback,
             ProgressCallback progressCallback,
             ErrorCallback errorCallback = nullptr);

    /**
     * @brief HEAD request (simple version) - fetches only headers
     * @param path Request path
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Head(const QString &path,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    /**
     * @brief HEAD request with custom headers - fetches only headers
     * @param path Request path
     * @param headers Request headers
     * @param responseCallback Response callback function
     * @param errorCallback Error callback function
     */
    void Head(const QString &path,
              const QMap<QString, QString> &headers,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    /**
     * @brief Download file with streaming support
     * @param path Request path
     * @param filePath Local file path to save
     * @param headers Request headers
     * @param progressCallback Progress callback for download tracking
     * @param errorCallback Error callback function
     * @param append Whether to append to existing file (resume download)
     */
    void downloadFile(const QString &path,
                      const QString &filePath,
                      const QMap<QString, QString> &headers = QMap<QString, QString>(),
                      SimpleProgressCallback progressCallback = nullptr,
                      ErrorCallback errorCallback = nullptr,
                      bool append = false);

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
     * @brief Enable/disable automatic redirect following
     * @param enable True to enable auto redirects
     */
    void setAutoRedirect(bool enable);

    /**
     * @brief Get current host
     * @return Current host
     */
    QString host() const { return m_host; }

    /**
     * @brief Get current port
     * @return Current port
     */
    quint16 port() const { return m_port; }

private:
    /**
     * @brief Convert headers map to string format
     * @param headers Headers map
     * @return Headers as string
     */
    QString headersToString(const QMap<QString, QString> &headers);

    /**
     * @brief Send request in thread-safe manner
     * @param method HTTP method
     * @param path Request path
     * @param data Request data
     * @param dataSize Size of request data
     * @param contentType Content type
     * @param headers Headers string
     * @param responseCallback Response callback
     * @param progressCallback Progress callback (enables streaming if not null)
     * @param errorCallback Error callback
     */
    void sendRequestThreadSafe(const QString &method,
                               const QString &path,
                               const void *data,
                               size_t dataSize,
                               const QString &contentType,
                               const QString &headers,
                               ResponseCallback responseCallback,
                               ProgressCallback progressCallback,
                               ErrorCallback errorCallback);

    /**
     * @brief Static callback for DAP SDK response (full)
     */
    static void staticResponseCallbackFull(void *response,
                                           size_t responseSize,
                                           dap_http_header_t *headers,
                                           void *obj,
                                           http_status_code_t statusCode);

    /**
     * @brief Static callback for DAP SDK progress (streaming data)
     */
    static void staticProgressCallback(void *data, size_t chunkSize, size_t totalSize, void *obj);

    /**
     * @brief Static callback for DAP SDK errors
     */
    static void staticErrorCallback(int errCode, void *obj);

    /**
     * @brief Context structure for callbacks
     */
    struct CallbackContext
    {
        ResponseCallback responseCallback;
        ProgressCallback progressCallback;
        ErrorCallback errorCallback;
        HttpClient *client;
        QFile *file;            // For file downloads
        size_t totalDownloaded; // Track total downloaded for file operations

        CallbackContext() : client(nullptr), file(nullptr), totalDownloaded(0) {}
        ~CallbackContext()
        {
            if (file)
            {
                file->close();
                delete file;
            }
        }
    };

    QString m_host;
    quint16 m_port;
    bool m_autoRedirect;

    // Thread safety
    mutable QMutex m_mutex;

    // Validation helper
    bool isValidHost(const QString &host) const;
};
