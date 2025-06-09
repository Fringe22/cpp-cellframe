#include "CellframeNodeHttpClient.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QEventLoop>
#include <QTimer>

CellframeNodeHttpClient::CellframeNodeHttpClient(QObject *parent)
    : QObject(parent)
{
}

CellframeNodeHttpClient::~CellframeNodeHttpClient()
{
}

// Send a POST request with JSON data and return the response body
std::string CellframeNodeHttpClient::post(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket)
{
    qDebug() << "CellframeNodeHttpClient::post: uri =" << QString::fromStdString(uri) << "isUnixSocket =" << isUnixSocket;
    
    // Check if Unix socket is requested - not supported by HttpClient
    if (isUnixSocket) {
        qWarning() << "CellframeNodeHttpClient: Unix sockets are not supported by HttpClient. URI:" << QString::fromStdString(uri);
        return std::string(); // Return empty string for Unix socket requests
    }
    
    QString host;
    quint16 port = 80;
    QString path = "/";

    // Parse URI for TCP connection
    QString uriStr = QString::fromStdString(uri);

    // Parse protocol - ignore https for now since async API doesn't support SSL
    if (uriStr.startsWith("https://"))
    {
        qWarning() << "CellframeNodeHttpClient: HTTPS not supported, using HTTP";
        port = 80;              // Use HTTP port instead
        uriStr = uriStr.mid(8); // Remove "https://"
    }
    else if (uriStr.startsWith("http://"))
    {
        port = 80;
        uriStr = uriStr.mid(7); // Remove "http://"
    }

    // Extract host, port and path
    int slashPos = uriStr.indexOf('/');
    QString hostPart;
    if (slashPos != -1)
    {
        hostPart = uriStr.left(slashPos);
        path = uriStr.mid(slashPos);
    }
    else
    {
        hostPart = uriStr;
        path = "/";
    }

    // Parse host:port
    int colonPos = hostPart.indexOf(':');
    if (colonPos != -1)
    {
        host = hostPart.left(colonPos);
        port = hostPart.mid(colonPos + 1).toUShort();
    }
    else
    {
        host = hostPart;
    }

    // Create HTTP client
    HttpClient client(host, port);

    // Convert QJsonObject to QByteArray
    QByteArray requestData = QJsonDocument(jsonObject).toJson();

    // Check if request is too large
    if (requestData.size() > 50 * 1024 * 1024)
    { // 50MB limit
        qWarning() << "CellframeNodeHttpClient: Request data is very large:" << requestData.size() << "bytes";
    }

    // Set up event loop to make async request synchronous
    QEventLoop eventLoop;
    QByteArray responseData;
    bool requestCompleted = false;
    bool requestError = false;
    int statusCode = 0;


    


    // Send POST request
    client.Post(path, requestData, "application/json", [&](const void *data, size_t dataSize, const QMap<QString, QString> &headers, int status)
                {
                    // Success callback
                    Q_UNUSED(headers)
                    statusCode = status;
                    if (data && dataSize > 0) {
                        responseData = QByteArray(static_cast<const char*>(data), dataSize);

                    } else {
                        qWarning() << "CellframeNodeHttpClient: Empty response data, status:" << status;
                    }
                    requestCompleted = true;
                    eventLoop.quit(); }, [&](int errorCode, const QString &errorMsg)
                {
                    // Error callback
                    qWarning() << "CellframeNodeHttpClient: HTTP error:" << errorCode << errorMsg;
                    requestError = true;
                    requestCompleted = true;
                    // Use QTimer::singleShot to ensure quit() is called in main thread
                    QTimer::singleShot(0, [&eventLoop]() {
                        eventLoop.quit();
                    });
                });

    // Add timeout to prevent hanging if SDK fails to call callbacks
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    timeoutTimer.setInterval(90000); // 90 seconds timeout (longer than dap-sdk 60s read timeout)
    connect(&timeoutTimer, &QTimer::timeout, [&]() {
        if (!requestCompleted) {
                         qWarning() << "CellframeNodeHttpClient: Request timeout after 90 seconds";
            requestError = true;
            requestCompleted = true;
            eventLoop.quit();
        }
    });
    timeoutTimer.start();

    // Wait for request to complete
    eventLoop.exec();
    
    // Stop timeout timer
    timeoutTimer.stop();

    // Enhanced error handling
    if (requestError)
    {
        qWarning() << "CellframeNodeHttpClient: Request failed with error";
        return std::string(); // Return empty string on error
    }

    if (responseData.isEmpty())
    {
        if (statusCode >= 200 && statusCode < 300)
        {
            qWarning() << "CellframeNodeHttpClient: Status OK but response is empty - possible buffer truncation";
        }
        else
        {
            qWarning() << "CellframeNodeHttpClient: Empty response with status:" << statusCode;
        }
        return std::string(); // Return empty string
    }



    // Return response data
    return responseData.toStdString();
}

// Static convenience method for quick POST requests
std::string CellframeNodeHttpClient::postJson(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket)
{
    CellframeNodeHttpClient client;
    return client.post(uri, jsonObject, isUnixSocket);
}
