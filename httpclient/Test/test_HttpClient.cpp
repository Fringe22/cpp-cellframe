#include "test_HttpClient.h"

extern "C" {
    #include "dap_client_http.h"
}

TestHttpClient::TestHttpClient(QObject *parent)
    : QObject(parent)
{
}

TestHttpClient::~TestHttpClient()
{
}

void TestHttpClient::initTestCase()
{
    // Initialize dap-sdk components
    QVERIFY2(dap_common_init("http_client_test", NULL) == 0,
             "Failed to initialize common module");

    QVERIFY2(dap_events_init(1, 0) == 0,
             "Failed to initialize events module");

    // Set global HTTP client timeouts (DAP SDK v5.3+)
    dap_client_http_set_timeouts(20000, 30000); // 20s connect, 30s read timeout
    qDebug() << "HTTP Client: Global timeouts set - connect: 20s, read: 30s";

    // Start event reactor
    dap_events_start();
}

void TestHttpClient::cleanupTestCase()
{
    // Release dap-sdk resources
    dap_common_deinit();
}

void TestHttpClient::testGetRequest()
{
    qDebug() << "\n=== Testing GET request to pub.cellframe.net ===";
    qDebug() << "Target: pub.cellframe.net:80 Path: /linux/cellframe-wallet/release-4.0/latest.amd64";

    HttpClient *client = new HttpClient("pub.cellframe.net", 80);
    client->setAutoRedirect(false); // Disable automatic redirects for manual handling

    // Use local event loop
    QEventLoop localLoop;
    bool testSuccess = false;
    
    // Create headers for GET request
    QMap<QString, QString> headers;
    headers["Accept"] = "text/plain";
    headers["User-Agent"] = "CellframeWallet-Test/1.0";

    client->Get("/linux/cellframe-wallet/release-4.0/latest.amd64", headers,
                [&testSuccess, &localLoop](const void *data, size_t dataSize, const QMap<QString, QString> &headers, int statusCode)
                {
                    qDebug() << "GET Response received:";
                    qDebug() << "Status code:" << statusCode;
                    qDebug() << "Data size:" << dataSize;

                    // Check for redirect status (301/302) and Location header
                    if (statusCode == 301 || statusCode == 302)
                    {
                        if (headers.contains("Location"))
                        {
                            QString location = headers["Location"];
                            qDebug() << "Redirect Location:" << location;
                            
                            // Check if location contains expected path elements
                            if (location.contains("cellframe-wallet") && location.contains(".deb"))
                            {
                                testSuccess = true;
                                qDebug() << "GET test PASSED - received valid redirect";
                            }
                        }
                    }
                    else if (statusCode == 200 && data && dataSize > 0)
                    {
                        QByteArray responseData(static_cast<const char *>(data), dataSize);
                        qDebug() << "Response data:" << responseData.left(100); // First 100 bytes
                        
                        if (!responseData.isEmpty())
                        {
                            testSuccess = true;
                            qDebug() << "GET test PASSED - received data";
                        }
                    }
                    else
                    {
                        qWarning() << "GET test - unexpected status:" << statusCode;
                    }
                    localLoop.quit();
                }, 
                [&localLoop](int errorCode, const QString &errorMsg)
                {
                    qWarning() << "GET Error:" << errorCode << errorMsg;
                    localLoop.quit();
                });

    // Wait for response (SDK guarantees callback will be called)
    localLoop.exec();

    // Cleanup
    delete client;

    // Verify test results
    QVERIFY2(testSuccess, "GET request to pub.cellframe.net failed");
}

void TestHttpClient::testPostRequest()
{
    qDebug() << "\n=== Testing POST request to dev.rpc.cellframe.net ===";
    qDebug() << "Target: dev.rpc.cellframe.net:80 Path: /";

    HttpClient *client = new HttpClient("dev.rpc.cellframe.net", 80);

    // Use local event loop
    QEventLoop localLoop;
    bool testSuccess = false;
    
    // Create JSON-RPC request
    QJsonObject jsonData;
    jsonData["jsonrpc"] = "2.0";
    jsonData["method"] = "version";
    jsonData["params"] = QJsonArray();
    jsonData["id"] = 1;

    QByteArray postData = QJsonDocument(jsonData).toJson();
    
    client->Post("/", postData, "application/json",
                 [&testSuccess, &localLoop](const void *data, size_t dataSize, const QMap<QString, QString> &headers, int statusCode)
                 {
                     Q_UNUSED(headers)
                     qDebug() << "POST Response received:";
                     qDebug() << "Status code:" << statusCode;
                     qDebug() << "Data size:" << dataSize;

                     if (statusCode == 200 && data && dataSize > 0)
                     {
                         QByteArray responseData(static_cast<const char *>(data), dataSize);
                         qDebug() << "Response data:" << responseData;

                         // Attempt to parse JSON
                         QJsonParseError parseError;
                         QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData, &parseError);
                         if (parseError.error == QJsonParseError::NoError && !jsonDoc.isNull())
                         {
                             QJsonObject respObj = jsonDoc.object();
                             qDebug() << "Parsed JSON response:" << jsonDoc.toJson(QJsonDocument::Compact);
                             
                             // Check for valid JSON-RPC response structure
                             if (respObj.contains("type") || respObj.contains("result") || respObj.contains("id"))
                             {
                                 testSuccess = true;
                                 qDebug() << "POST test PASSED - received valid JSON-RPC response";
                             }
                         }
                     }
                     else
                     {
                         qWarning() << "POST test - unexpected status:" << statusCode;
                     }
                     localLoop.quit();
                 }, 
                 [&localLoop](int errorCode, const QString &errorMsg)
                 {
                     qWarning() << "POST Error:" << errorCode << errorMsg;
                     localLoop.quit();
                 });

    // Wait for response (SDK guarantees callback will be called)
    localLoop.exec();

    // Cleanup
    delete client;

    // Verify test results
    QVERIFY2(testSuccess, "POST request to dev.rpc.cellframe.net failed");
}

QTEST_GUILESS_MAIN(TestHttpClient) 