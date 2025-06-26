#pragma once

#include <QObject>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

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
    void testStreamingRequest();
    void testFileDownload();
    void testResumeDownload();
};
