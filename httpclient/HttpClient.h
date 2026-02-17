#pragma once

#include <string>
#include <map>
#include <mutex>
#include <functional>
#include <cstdint>
#include <fstream>
#include <memory>

extern "C"
{
#include "dap_client_http.h"
#include "dap_http_header.h"
}

/**
 * @brief HttpClient class - pure C++ wrapper for dap-sdk HTTP client
 * Supports: headers in callbacks, redirects, streaming, thread safety, file downloads
 */
class HttpClient
{
public:
    /**
     * @brief Response callback with headers
     */
    using ResponseCallback = std::function<void(const void *data, size_t dataSize,
                                                const std::map<std::string, std::string> &headers,
                                                int statusCode)>;

    /**
     * @brief Progress callback for streaming/file downloads
     */
    using ProgressCallback = std::function<void(const void *data, size_t chunkSize, size_t totalSize)>;

    /**
     * @brief Simple progress callback (legacy compatibility)
     */
    using SimpleProgressCallback = std::function<void(size_t downloaded, size_t total)>;

    /**
     * @brief Error callback
     */
    using ErrorCallback = std::function<void(int errorCode, const std::string &errorMsg)>;

    HttpClient();
    HttpClient(const std::string &host, uint16_t port);
    virtual ~HttpClient();

    void Get(const std::string &path,
             ResponseCallback responseCallback,
             ErrorCallback errorCallback = nullptr);

    void Get(const std::string &path,
             const std::map<std::string, std::string> &headers,
             ResponseCallback responseCallback,
             ErrorCallback errorCallback = nullptr);

    void Get(const std::string &path,
             const std::map<std::string, std::string> &headers,
             ResponseCallback responseCallback,
             ProgressCallback progressCallback,
             ErrorCallback errorCallback = nullptr);

    void Head(const std::string &path,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    void Head(const std::string &path,
              const std::map<std::string, std::string> &headers,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    void downloadFile(const std::string &path,
                      const std::string &filePath,
                      const std::map<std::string, std::string> &headers = {},
                      SimpleProgressCallback progressCallback = nullptr,
                      ErrorCallback errorCallback = nullptr,
                      bool append = false);

    void Post(const std::string &path,
              const void *data,
              size_t dataSize,
              const std::string &contentType,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    void Post(const std::string &path,
              const void *data,
              size_t dataSize,
              const std::string &contentType,
              const std::map<std::string, std::string> &headers,
              ResponseCallback responseCallback,
              ErrorCallback errorCallback = nullptr);

    void Put(const std::string &path,
             const void *data,
             size_t dataSize,
             const std::string &contentType,
             ResponseCallback responseCallback,
             ErrorCallback errorCallback = nullptr);

    void Delete(const std::string &path,
                ResponseCallback responseCallback,
                ErrorCallback errorCallback = nullptr);

    void setHost(const std::string &host);
    void setPort(uint16_t port);
    void setAutoRedirect(bool enable);

    std::string host() const;
    uint16_t port() const;

private:
    std::string headersToString(const std::map<std::string, std::string> &headers);

    void sendRequestThreadSafe(const std::string &method,
                               const std::string &path,
                               const void *data,
                               size_t dataSize,
                               const std::string &contentType,
                               const std::string &headers,
                               ResponseCallback responseCallback,
                               ProgressCallback progressCallback,
                               ErrorCallback errorCallback);

    static void staticResponseCallbackFull(void *response,
                                           size_t responseSize,
                                           dap_http_header_t *headers,
                                           void *obj,
                                           http_status_code_t statusCode);

    static void staticProgressCallback(void *data, size_t chunkSize, size_t totalSize, void *obj);

    static void staticErrorCallback(int errCode, void *obj);

    struct CallbackContext
    {
        ResponseCallback responseCallback;
        ProgressCallback progressCallback;
        ErrorCallback errorCallback;
        HttpClient *client;
        std::shared_ptr<std::ofstream> file;
        size_t totalDownloaded;

        CallbackContext() : client(nullptr), totalDownloaded(0) {}
    };

    std::string m_host;
    uint16_t m_port;
    bool m_autoRedirect;

    mutable std::mutex m_mutex;

    bool isValidHost(const std::string &host) const;
};
