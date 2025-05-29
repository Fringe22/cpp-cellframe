#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QMap>
#include <functional>

#ifndef DAP_CLIENT_HTTP_MOCK
// Include DAP SDK headers when not mocking
extern "C"
{
// #include "dap_client.h"
#include "dap_client_http.h"
}
#else
// Define minimal types needed for mocks
typedef void (*dap_client_http_callback_data_t)(void *, size_t, void *, int);
typedef void (*dap_client_http_callback_error_t)(int, void *);
typedef int http_status_code_t;
#endif

/**
 * @brief HttpClient class - Qt wrapper for dap-sdk HTTP client
 * Replaces httplib functionality in the cellframe-wallet project
 */
class HttpClient : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief Response callback function type
     * @param data Pointer to response data
     * @param dataSize Size of response data
     * @param statusCode HTTP status code
     */
    using ResponseCallback = std::function<void(const void *data, size_t dataSize, int statusCode)>;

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
     * @brief GET request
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
     * @brief POST request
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
     * @brief Set connection timeout
     * @param timeoutMs Timeout in milliseconds
     */
    void setConnectTimeout(int timeoutMs);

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

private:
    /**
     * @brief Convert headers to string
     * @param headers Headers map
     * @return Headers string
     */
    QString headersToString(const QMap<QString, QString> &headers);

    /**
     * @brief Helper function to send request
     * @param method HTTP method
     * @param path Path
     * @param data Data (can be nullptr)
     * @param dataSize Data size
     * @param contentType Content type
     * @param headers Headers
     * @param responseCallback Response callback
     * @param errorCallback Error callback
     */
    void sendRequest(const QString &method,
                     const QString &path,
                     const void *data,
                     size_t dataSize,
                     const QString &contentType,
                     const QString &headers,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback);

    /**
     * @brief Static callback method for dap-sdk response
     * @param response Pointer to response data
     * @param responseSize Response data size
     * @param obj User pointer
     * @param statusCode HTTP status code
     */
    static void staticResponseCallback(void *response,
                                       size_t responseSize,
                                       void *obj,
                                       http_status_code_t statusCode);

    /**
     * @brief Static callback method for dap-sdk errors
     * @param errCode Error code
     * @param obj User pointer
     */
    static void staticErrorCallback(int errCode, void *obj);

    struct CallbackContext
    {
        ResponseCallback responseCallback;
        ErrorCallback errorCallback;
        HttpClient *client;
    };

    QString m_host;
    quint16 m_port;
    int m_connectTimeoutMs;
};