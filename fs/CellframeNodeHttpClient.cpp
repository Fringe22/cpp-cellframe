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

    // For large requests, we might need to use chunked handling
    // or increase buffer size in dap_client_http

    // Create HTTP client
    HttpClient client(QString::fromStdString(uri), isUnixSocket ? 0 : 80);

    // Convert QJsonObject to QByteArray
    QByteArray requestData = QJsonDocument(jsonObject).toJson();

    // Check if request is too large
    if (requestData.size() > 32768)
    { // 32KB is a reasonable limit
        qWarning() << "CellframeNodeHttpClient: Request data is very large:" << requestData.size() << "bytes";
    }

    // Set up event loop to make async request synchronous
    QEventLoop eventLoop;
    QByteArray responseData;
    bool requestCompleted = false;
    bool requestError = false;
    int statusCode = 0;

    // Set timeout (increased for large responses)
    client.setConnectTimeout(30000); // 30 seconds

    // Send POST request
    client.Post("/", requestData, "application/json", [&](const void *data, size_t dataSize, int status)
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

    // Handle possible error with buffer overflow
    if (requestError || responseData.isEmpty())
    {
        qWarning() << "CellframeNodeHttpClient: Error occurred or empty response";
        if (statusCode >= 200 && statusCode < 300)
        {
            // This might be a case where response is valid but too large
            qWarning() << "CellframeNodeHttpClient: Status code is OK but response might be truncated";
        }
    }

    // Return response data (might be empty if error occurred)
    return responseData.toStdString();
}

// Static convenience method for quick POST requests
std::string CellframeNodeHttpClient::postJson(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket)
{
    CellframeNodeHttpClient client;
    return client.post(uri, jsonObject, isUnixSocket);
}