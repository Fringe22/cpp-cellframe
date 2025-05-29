# HttpClient

**HttpClient** is a Qt wrapper for the DAP SDK HTTP client that replaces the httplib library in the cellframe-wallet project.

## Features

* Asynchronous HTTP requests:
  * GET
  * POST
  * PUT
  * DELETE
* Custom headers support
* Connection timeout configuration
* Response and error handling through callback functions

## Dependencies

* Qt6 Core
* DAP SDK (dap_client, dap_core, dap_crypto)

## Usage

### Basic Usage

```cpp
#include "HttpClient.h"

// Create instance
HttpClient client("api.example.com", 443);

// GET request
client.Get("/api/data", 
    // Success response handling
    [](const void* data, size_t size, int statusCode) {
        // Process response data
        QByteArray response(static_cast<const char*>(data), size);
        qDebug() << "Status:" << statusCode;
        qDebug() << "Response:" << response;
    },
    // Error handling
    [](int errorCode, const QString& errorMsg) {
        qDebug() << "Error:" << errorMsg;
    }
);
```

### POST Request with JSON

```cpp
// Prepare JSON data
QByteArray jsonData = "{\"name\":\"Test\",\"value\":123}";

// Custom headers
QMap<QString, QString> headers;
headers["Content-Type"] = "application/json";
headers["Authorization"] = "Bearer YOUR_TOKEN";

// POST request
client.Post("/api/create", jsonData, "application/json", headers,
    // Success response handling
    [](const void* data, size_t size, int statusCode) {
        // Process response data
    },
    // Error handling
    [](int errorCode, const QString& errorMsg) {
        // Handle errors
    }
);
```

### Client Configuration

```cpp
HttpClient client;

// Set connection parameters
client.setHost("api.example.com");
client.setPort(8080);
client.setConnectTimeout(30000); // 30 seconds
```

## Project Integration

### CMakeLists.txt

```cmake
# Include httpclient
add_subdirectory(cellframe-ui-sdk/cellframenode/httpclient)

# Link to your project
target_link_libraries(your_target
    httpclient
)
```

## Example

See the full example in [Example.cpp](Example.cpp).

## Implementation

HttpClient uses low-level C API from DAP SDK:
* `dap_client_http_set_connect_timeout_ms` - set connection timeout
* `dap_client_http_request` - perform HTTP request

All operations are performed asynchronously, with results handled through callback functions.

## Testing

The HttpClient class is thoroughly tested with both integration and unit tests. To run the tests:

```bash
# Enable tests in CMake
cmake -DBUILD_HTTPCLIENT_TESTS=ON ..

# Build tests
make httpclient_tests httpclient_mock_tests

# Run tests
./httpclient_mock_tests  # Unit tests with mocks (works offline)
./httpclient_tests       # Integration tests (requires internet)
```

> **IMPORTANT NOTE:** Integration tests (`httpclient_tests`) may fail due to issues with DAP SDK initialization. 
> The mock tests (`httpclient_mock_tests`) are more reliable for automated testing. Integration tests should 
> be run manually in a properly initialized DAP SDK environment.

See [tests/README.md](tests/README.md) for detailed information about the testing.

## Differences from httplib

* Full asynchronous support
* Integration with DAP SDK ecosystem
* More compact API with callback functions
* Easy integration with Qt projects

# HttpClient Module

HttpClient является легковесной Qt-оберткой для HTTP API из dap-sdk, позволяющей выполнять HTTP запросы (GET, POST, PUT, DELETE).

## Особенности

- Поддержка основных HTTP методов (GET, POST, PUT, DELETE)
- Асинхронное API на основе функций обратного вызова
- Поддержка заголовков HTTP
- Интеграция с dap-sdk

## Зависимости

- Qt6 (Core)
- dap-sdk (core, crypto, client)

## Использование

### Инициализация

```cpp
// Создание клиента с указанием хоста и порта
HttpClient client("example.com", 443);

// Или создание клиента и настройка параметров позже
HttpClient client;
client.setHost("example.com");
client.setPort(443);
client.setConnectTimeout(5000); // 5 секунд
```

### GET запрос

```cpp
// Простой GET запрос
client.Get("/api/resource", 
    [](const void* data, size_t dataSize, int statusCode) {
        // Обработка успешного ответа
        QByteArray responseData(static_cast<const char*>(data), dataSize);
        qDebug() << "Response status:" << statusCode;
        qDebug() << "Data:" << responseData;
    },
    [](int errorCode, const QString& errorMsg) {
        // Обработка ошибки
        qDebug() << "Error:" << errorCode << "-" << errorMsg;
    }
);

// GET запрос с заголовками
QMap<QString, QString> headers;
headers["Authorization"] = "Bearer token123";
headers["Accept"] = "application/json";

client.Get("/api/resource", headers,
    [](const void* data, size_t dataSize, int statusCode) {
        // Обработка успешного ответа
    },
    [](int errorCode, const QString& errorMsg) {
        // Обработка ошибки
    }
);
```

### POST запрос

```cpp
// POST запрос с JSON данными
QByteArray jsonData = "{\"name\":\"John\",\"age\":30}";
client.Post("/api/resource", jsonData, "application/json",
    [](const void* data, size_t dataSize, int statusCode) {
        // Обработка успешного ответа
    },
    [](int errorCode, const QString& errorMsg) {
        // Обработка ошибки
    }
);

// POST запрос с заголовками
QMap<QString, QString> headers;
headers["Authorization"] = "Bearer token123";

client.Post("/api/resource", jsonData, "application/json", headers,
    [](const void* data, size_t dataSize, int statusCode) {
        // Обработка успешного ответа
    },
    [](int errorCode, const QString& errorMsg) {
        // Обработка ошибки
    }
);
```

### PUT запрос

```cpp
// PUT запрос с данными
QByteArray data = "..";
client.Put("/api/resource/123", data, "application/json",
    [](const void* data, size_t dataSize, int statusCode) {
        // Обработка успешного ответа
    },
    [](int errorCode, const QString& errorMsg) {
        // Обработка ошибки
    }
);
```

### DELETE запрос

```cpp
// DELETE запрос
client.Delete("/api/resource/123",
    [](const void* data, size_t dataSize, int statusCode) {
        // Обработка успешного ответа
    },
    [](int errorCode, const QString& errorMsg) {
        // Обработка ошибки
    }
);
```

## Сборка

### Основная сборка

Модуль HttpClient можно собрать как часть проекта cellframe-ui-sdk:

```bash
cd /path/to/cellframe-wallet
mkdir -p build && cd build
cmake ..
make
```