#pragma once

#include <QObject>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>
#include <QEventLoop>
#include <QtTest>
#include "../HttpClient.h"

// Add headers for dap-sdk initialization
extern "C"
{
#include "dap_common.h"
#include "dap_events.h"
#include "dap_client.h"
}

class TestHttpClient : public QObject
{
    Q_OBJECT

public:
    explicit TestHttpClient(QObject *parent = nullptr);
    virtual ~TestHttpClient();

private slots:
    void initTestCase();
    void cleanupTestCase();
    
    void testGetRequest();
    void testPostRequest();

private:
    void handleVersionResponse(const void* data, size_t dataSize, int statusCode);
    void handleRpcResponse(const void* data, size_t dataSize, int statusCode);
    void handleGetError(int errorCode, const QString& errorMsg);
    void handlePostError(int errorCode, const QString& errorMsg);

    bool m_testGetSuccess;
    bool m_testPostSuccess;
    int m_completedRequests;
    static const int EXPECTED_REQUESTS = 2;
    QEventLoop m_eventLoop;
}; 