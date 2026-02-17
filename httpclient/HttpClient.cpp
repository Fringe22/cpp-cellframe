#include "HttpClient.h"

#include <cstdio>
#include <cstring>
#include <regex>
#include <filesystem>

HttpClient::HttpClient()
    : m_host(""), m_port(0), m_autoRedirect(true)
{
}

HttpClient::HttpClient(const std::string &host, uint16_t port)
    : m_autoRedirect(true)
{
    if(isValidHost(host))
    {
        m_host = host;
    }
    else
    {
        fprintf(stderr, "[HttpClient] Invalid host provided: %s\n", host.c_str());
        m_host = "";
    }

    if(port > 0 && port <= 65535)
    {
        m_port = port;
    }
    else
    {
        fprintf(stderr, "[HttpClient] Invalid port provided: %u\n", static_cast<unsigned>(port));
        m_port = 0;
    }
}

HttpClient::~HttpClient()
{
}

void HttpClient::Get(const std::string &path,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    Get(path, std::map<std::string, std::string>(), responseCallback, nullptr, errorCallback);
}

void HttpClient::Get(const std::string &path,
                     const std::map<std::string, std::string> &headers,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    auto emptyProgressCallback = [](const void*, size_t, size_t) {};
    Get(path, headers, responseCallback, emptyProgressCallback, errorCallback);
}

void HttpClient::Get(const std::string &path,
                     const std::map<std::string, std::string> &headers,
                     ResponseCallback responseCallback,
                     ProgressCallback progressCallback,
                     ErrorCallback errorCallback)
{
    std::string headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, progressCallback, errorCallback);
}

void HttpClient::Head(const std::string &path,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    Head(path, std::map<std::string, std::string>(), responseCallback, errorCallback);
}

void HttpClient::Head(const std::string &path,
                      const std::map<std::string, std::string> &headers,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    std::string headersStr = headersToString(headers);
    sendRequestThreadSafe("HEAD", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::downloadFile(const std::string &path,
                              const std::string &filePath,
                              const std::map<std::string, std::string> &headers,
                              SimpleProgressCallback progressCallback,
                              ErrorCallback errorCallback,
                              bool append)
{
    // Create directory if it doesn't exist
    std::filesystem::path fsPath(filePath);
    std::filesystem::path parentDir = fsPath.parent_path();
    if(!parentDir.empty() && !std::filesystem::exists(parentDir))
    {
        std::error_code ec;
        std::filesystem::create_directories(parentDir, ec);
        if(ec)
        {
            if(errorCallback)
            {
                errorCallback(-1, "Failed to create directory: " + ec.message());
            }
            return;
        }
    }

    // Open file
    auto openMode = std::ios::binary | (append ? std::ios::app : std::ios::trunc);
    auto filePtr = std::make_shared<std::ofstream>(filePath, openMode);

    if(!filePtr->is_open())
    {
        std::string errorMsg = "Failed to open file for writing: " + filePath;
        if(errorCallback)
        {
            errorCallback(-1, errorMsg);
        }
        return;
    }

    size_t existingSize = 0;
    if(append)
    {
        std::error_code ec;
        auto fSize = std::filesystem::file_size(filePath, ec);
        existingSize = ec ? 0 : static_cast<size_t>(fSize);
    }

    auto totalDownloaded = std::make_shared<size_t>(existingSize);

    std::string headersStr = headersToString(headers);
    sendRequestThreadSafe("GET", path, nullptr, 0, "text/plain", headersStr,
                          // Response callback
                          [filePtr, progressCallback, totalDownloaded](const void *response, size_t responseSize,
                                                                       const std::map<std::string, std::string> &,
                                                                       int statusCode)
                          {
            if(statusCode == 200 && response && responseSize > 0)
            {
                filePtr->write(static_cast<const char*>(response),
                               static_cast<std::streamsize>(responseSize));
                if(filePtr->good())
                {
                    *totalDownloaded += responseSize;
                    filePtr->close();

                    if(progressCallback)
                    {
                        progressCallback(*totalDownloaded, *totalDownloaded);
                    }
                }
            } },
                          // Progress callback
                          [filePtr, progressCallback, totalDownloaded](const void *data, size_t chunkSize, size_t totalSize)
                          {
            if(data && chunkSize > 0)
            {
                filePtr->write(static_cast<const char*>(data),
                               static_cast<std::streamsize>(chunkSize));
                if(filePtr->good())
                {
                    filePtr->flush();
                    *totalDownloaded += chunkSize;
                }
            }

            if(progressCallback)
            {
                progressCallback(*totalDownloaded, totalSize);
            } },
                          // Error callback
                          [filePtr, errorCallback](int errCode, const std::string &errorMsg)
                          {
            filePtr->close();
            if(errorCallback)
            {
                errorCallback(errCode, errorMsg);
            } });
}

void HttpClient::Post(const std::string &path,
                      const void *data,
                      size_t dataSize,
                      const std::string &contentType,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    Post(path, data, dataSize, contentType, std::map<std::string, std::string>(),
         responseCallback, errorCallback);
}

void HttpClient::Post(const std::string &path,
                      const void *data,
                      size_t dataSize,
                      const std::string &contentType,
                      const std::map<std::string, std::string> &headers,
                      ResponseCallback responseCallback,
                      ErrorCallback errorCallback)
{
    std::string headersStr = headersToString(headers);
    sendRequestThreadSafe("POST", path, data, dataSize, contentType, headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::Put(const std::string &path,
                     const void *data,
                     size_t dataSize,
                     const std::string &contentType,
                     ResponseCallback responseCallback,
                     ErrorCallback errorCallback)
{
    std::string headersStr;
    sendRequestThreadSafe("PUT", path, data, dataSize, contentType, headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::Delete(const std::string &path,
                        ResponseCallback responseCallback,
                        ErrorCallback errorCallback)
{
    std::string headersStr;
    sendRequestThreadSafe("DELETE", path, nullptr, 0, "text/plain", headersStr,
                          responseCallback, nullptr, errorCallback);
}

void HttpClient::setHost(const std::string &host)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_host = host;
}

void HttpClient::setPort(uint16_t port)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_port = port;
}

void HttpClient::setAutoRedirect(bool enable)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_autoRedirect = enable;
}

std::string HttpClient::host() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_host;
}

uint16_t HttpClient::port() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_port;
}

std::string HttpClient::headersToString(const std::map<std::string, std::string> &headers)
{
    std::string result;
    for(const auto &[key, value] : headers)
    {
        result += key + ": " + value + "\r\n";
    }
    return result;
}

void HttpClient::sendRequestThreadSafe(const std::string &method,
                                       const std::string &path,
                                       const void *data,
                                       size_t dataSize,
                                       const std::string &contentType,
                                       const std::string &headers,
                                       ResponseCallback responseCallback,
                                       ProgressCallback progressCallback,
                                       ErrorCallback errorCallback)
{
    std::string host;
    uint16_t port;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        host = m_host;
        port = m_port;
    }

    if(host.empty() || port == 0 || !isValidHost(host) || port > 65535)
    {
        fprintf(stderr, "[HttpClient] Invalid host or port configuration\n");
        if(errorCallback)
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

    bool autoRedirect;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        autoRedirect = m_autoRedirect;
    }

    // Choose appropriate request function based on features needed
    if(progressCallback)
    {
        dap_client_http_request_async(
            nullptr,
            host.c_str(),
            port,
            method.c_str(),
            contentType.c_str(),
            path.c_str(),
            data,
            dataSize,
            nullptr,
            HttpClient::staticResponseCallbackFull,
            HttpClient::staticErrorCallback,
            nullptr,
            HttpClient::staticProgressCallback,
            context,
            headers.empty() ? nullptr : const_cast<char *>(headers.c_str()),
            autoRedirect
        );
    }
    else
    {
        dap_client_http_request_simple_async(
            nullptr,
            host.c_str(),
            port,
            method.c_str(),
            contentType.c_str(),
            path.c_str(),
            data,
            dataSize,
            nullptr,
            HttpClient::staticResponseCallbackFull,
            HttpClient::staticErrorCallback,
            context,
            headers.empty() ? nullptr : const_cast<char *>(headers.c_str()),
            autoRedirect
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
    if(!context)
        return;

    // Parse headers into std::map
    std::map<std::string, std::string> headerMap;
    if(headers)
    {
        struct dap_http_header *currentHeader = headers;
        while(currentHeader)
        {
            if(currentHeader->name && currentHeader->value)
            {
                std::string headerName(currentHeader->name, currentHeader->namesz);
                std::string headerValue(currentHeader->value, currentHeader->valuesz);
                headerMap[headerName] = headerValue;
            }
            currentHeader = currentHeader->next;
        }
    }

    // Call user response callback with headers
    if(context->responseCallback)
    {
        context->responseCallback(response, responseSize, headerMap, statusCode);
    }

    delete context;
}

void HttpClient::staticProgressCallback(void *data, size_t chunkSize, size_t totalSize, void *obj)
{
    CallbackContext *context = static_cast<CallbackContext *>(obj);
    if(!context)
        return;

    context->totalDownloaded += chunkSize;

    if(context->progressCallback)
    {
        context->progressCallback(data, chunkSize, totalSize);
    }
}

void HttpClient::staticErrorCallback(int errCode, void *obj)
{
    CallbackContext *context = static_cast<CallbackContext *>(obj);
    if(!context)
        return;

    if(context->errorCallback)
    {
        std::string errorMsg;

        switch(errCode)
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
            if(errCode > 0)
            {
                char errBuf[256] = {0};
                strerror_r(errCode, errBuf, sizeof(errBuf));
                errorMsg = std::string("System error (") + std::to_string(errCode) + "): " + errBuf;
            }
            else
            {
                errorMsg = "HTTP error code: " + std::to_string(errCode);
            }
            break;
        }

        context->errorCallback(errCode, errorMsg);
    }

    delete context;
}

bool HttpClient::isValidHost(const std::string &host) const
{
    if(host.empty())
    {
        return false;
    }

    // Check for HTTP header injection and control characters
    for(unsigned char c : host)
    {
        if(c == '\r' || c == '\n' || c <= 0x1F || c == 0x7F)
        {
            return false;
        }
    }

    // Check for basic invalid characters
    for(char c : host)
    {
        if(c == '<' || c == '>' || c == '"' || c == '\'' || c == ' ' || c == '\t')
        {
            return false;
        }
    }

    // Basic IP address pattern check (IPv4)
    static const std::regex ipRegex(
        R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
    if(std::regex_match(host, ipRegex))
    {
        return true;
    }

    // Validate as domain name (basic RFC check)
    static const std::regex domainRegex(
        R"(^[a-zA-Z0-9]([a-zA-Z0-9\-]{0,61}[a-zA-Z0-9])?(\.[a-zA-Z0-9]([a-zA-Z0-9\-]{0,61}[a-zA-Z0-9])?)*$)");
    if(!std::regex_match(host, domainRegex))
    {
        return false;
    }

    // Check for invalid domain patterns
    if(host.find("..") != std::string::npos ||
       host.front() == '.' || host.back() == '.' ||
       host.front() == '-' || host.back() == '-')
    {
        return false;
    }

    return true;
}
