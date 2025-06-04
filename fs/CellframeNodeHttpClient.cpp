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
    qDebug() << "CellframeNodeHttpClient: Sending POST request to" << QString::fromStdString(uri);

    QString host;
    quint16 port = 80;
    QString path = "/";

    // Parse URI if not Unix socket
    if (!isUnixSocket)
    {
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
    }
    else
    {
        // For Unix socket, use the path directly
        host = QString::fromStdString(uri);
        port = 0; // Indicate Unix socket
        path = "/";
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

    // Set timeout (increased for large responses)
    client.setConnectTimeout(30000);              // 30 seconds
    client.setMaxResponseSize(100 * 1024 * 1024); // 100MB max response

    // Send POST request
    client.Post(path, requestData, "application/json", [&](const void *data, size_t dataSize, int status)
                {
                    // Success callback
                    statusCode = status;
                    if (data && dataSize > 0) {
                        responseData = QByteArray(static_cast<const char*>(data), dataSize);
                        qDebug() << "CellframeNodeHttpClient: Received response, size:" << dataSize 
                                 << "bytes, status:" << status;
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
                    eventLoop.quit(); });

    // Set a timeout for the request
    QTimer::singleShot(35000, &eventLoop, [&]()
                       {
        if (!requestCompleted) {
            qWarning() << "CellframeNodeHttpClient: HTTP request timeout";
            requestError = true;
            eventLoop.quit();
        } });

    // Wait for request to complete
    eventLoop.exec();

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

    // Log response size for debugging
    qDebug() << "CellframeNodeHttpClient: Returning response of" << responseData.size() << "bytes";

    // Return response data
    return responseData.toStdString();
}

// Static convenience method for quick POST requests
std::string CellframeNodeHttpClient::postJson(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket)
{
    CellframeNodeHttpClient client;
    return client.post(uri, jsonObject, isUnixSocket);
}
