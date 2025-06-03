# HttpClient - Enhanced Qt Wrapper for dap-sdk HTTP Client

Modern HTTP client for Qt applications based on dap-sdk. Replaces httplib functionality in cellframe-wallet project with extended capabilities.

## New Features (v2.0)

### 🔧 Key Improvements
- **Headers in callbacks** - Access to HTTP headers for redirect handling
- **Automatic redirects** - Support for HTTP redirects 301, 302, 303, 307, 308
- **HTTP streaming** - Stream file downloads with chunk processing
- **Thread safety** - Thread-safe operations for multi-threaded applications
- **Response pagination** - Buffer size management for large responses
- **SSL/HTTPS support** - Secure connections
- **Progress tracking** - Progress callbacks for file downloads

### 📊 Architectural Improvements
- Integration with new dap-sdk features
- Replacement of httplib with native dap-sdk HTTP client
- Enhanced error handling and timeout management
- Memory-efficient data processing for large responses

## Usage Examples

### Basic GET Request
```cpp
HttpClient client("api.example.com", 443);
client.setSSL(true);

client.Get("/api/version", [](const void* data, size_t size, int statusCode) {
    if (statusCode == 200) {
        QByteArray response((const char*)data, size);
        qDebug() << "Version:" << response;
    }
});
```

### GET with Headers Support (for Redirects)
```cpp
QMap<QString, QString> headers;
headers["User-Agent"] = "Cellframe-Wallet/1.0";

client.GetWithHeaders("/api/data", headers, 
    [](const void* data, size_t size, const QMap<QString, QString>& responseHeaders, int statusCode) {
        if (statusCode >= 300 && statusCode < 400) {
            QString location = responseHeaders.value("Location");
            qDebug() << "Redirected to:" << location;
        }
    });
```

### File Download with Progress
```cpp
client.GetFile("/downloads/large-file.zip", {},
    [](const void* data, size_t size, int statusCode) {
        // Final response handler
        qDebug() << "Download completed, size:" << size;
    },
    [](size_t downloaded, size_t total) {
        // Progress callback
        double progress = total > 0 ? (double)downloaded / total * 100.0 : 0.0;
        qDebug() << "Download progress:" << progress << "%";
    });
```

### Streaming Large Files
```cpp
client.GetStream("/api/large-dataset", {},
    [](const void* chunk, size_t chunkSize, bool isLast) {
        // Process data chunk by chunk
        processDataChunk(chunk, chunkSize);
        if (isLast) {
            qDebug() << "Streaming completed";
        }
    });
```

### POST Request with JSON
```cpp
QJsonObject json;
json["action"] = "test";
json["data"] = "example";

QJsonDocument doc(json);
QByteArray data = doc.toJson();

client.Post("/api/action", data, "application/json",
    [](const void* response, size_t size, int statusCode) {
        qDebug() << "Response status:" << statusCode;
    });
```

### Thread-Safe Operations
```cpp
// HttpClient is thread-safe and can be used from any thread
QThread* workerThread = new QThread;
HttpClient* client = new HttpClient("api.example.com", 443);
client->moveToThread(workerThread);

// Make requests from worker thread
QMetaObject::invokeMethod(client, [client]() {
    client->Get("/api/data", responseCallback);
});
```

## Configuration Options

### Connection Settings
```cpp
client.setHost("api.example.com");
client.setPort(443);
client.setSSL(true);
client.setConnectTimeout(30000); // 30 seconds
```

### Response Handling
```cpp
client.setMaxResponseSize(1024 * 1024 * 50); // 50MB max
client.setAutoRedirect(true, 10); // Follow up to 10 redirects
```

## API Reference

### Core Methods

#### GET Requests
- `Get(path, callback)` - Simple GET request
- `Get(path, headers, callback)` - GET with custom headers
- `GetWithHeaders(path, headers, callback)` - GET with headers in response
- `GetFile(path, headers, callback, progressCallback)` - File download
- `GetStream(path, headers, streamCallback)` - Streaming download

#### POST Requests
- `Post(path, data, contentType, callback)` - Simple POST
- `Post(path, data, contentType, headers, callback)` - POST with headers
- `PostWithHeaders(path, data, contentType, headers, callback)` - POST with response headers

#### Other HTTP Methods
- `Put(path, data, contentType, callback)` - PUT request
- `Delete(path, callback)` - DELETE request

### Configuration Methods
- `setHost(host)` - Set server hostname
- `setPort(port)` - Set server port
- `setSSL(enabled)` - Enable/disable SSL
- `setConnectTimeout(ms)` - Set connection timeout
- `setMaxResponseSize(bytes)` - Set maximum response size
- `setAutoRedirect(enabled, maxRedirects)` - Configure redirect handling

### Callback Types
```cpp
using ResponseCallback = std::function<void(const void *data, size_t dataSize, int statusCode)>;
using ResponseCallbackWithHeaders = std::function<void(const void *data, size_t dataSize, 
                                                      const QMap<QString, QString> &headers, 
                                                      int statusCode)>;
using ProgressCallback = std::function<void(size_t downloaded, size_t total)>;
using StreamCallback = std::function<void(const void *chunk, size_t chunkSize, bool isLast)>;
using ErrorCallback = std::function<void(int errorCode, const QString &errorMsg)>;
```

## Integration Notes

### dap-sdk Dependencies
- Requires dap-sdk with HTTP client support
- Uses `dap_client_http.h` and `dap_http_header.h`
- Thread-safe operations through dap-sdk event system

### Qt Integration
- Inherits from QObject for signal/slot support
- Thread-safe operations with QMutex
- Qt containers for headers and data

### Migration from httplib
HttpClient provides drop-in replacement for common httplib patterns:

**Before (httplib):**
```cpp
httplib::Client client("api.example.com", 443);
auto result = client.Get("/api/data");
if (result && result->status == 200) {
    // Process result->body
}
```

**After (HttpClient):**
```cpp
HttpClient client("api.example.com", 443);
client.Get("/api/data", [](const void* data, size_t size, int status) {
    if (status == 200) {
        QByteArray response((const char*)data, size);
        // Process response
    }
});
```

## Build Requirements

- Qt 6.x
- dap-sdk with HTTP client support
- CMake 3.10+
- C++17 compatible compiler

## Testing

Run tests with:
```bash
cd Test
qmake && make && ./test_HttpClient
```

## License

This component is part of the cellframe-wallet project.