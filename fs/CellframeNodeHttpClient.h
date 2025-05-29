#pragma once

#include <string>
#include <QObject>
#include <QJsonObject>
#include "httpclient/HttpClient.h"

/**
 * @brief CellframeNodeHttpClient class
 * Wrapper around HttpClient for use in cellframenode module
 * Replaces httplib functionality with dap-sdk HttpClient
 */
class CellframeNodeHttpClient : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructor
     * @param parent Parent object
     */
    explicit CellframeNodeHttpClient(QObject *parent = nullptr);

    /**
     * @brief Destructor
     */
    virtual ~CellframeNodeHttpClient();

    /**
     * @brief Send a POST request with JSON data
     * @param uri URI to send request to
     * @param jsonObject JSON data to send
     * @param isUnixSocket Whether the URI is a Unix socket
     * @return Response body as string
     */
    std::string post(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket = false);

    /**
     * @brief Static convenience method for quick POST requests
     * @param uri URI to send request to
     * @param jsonObject JSON data to send
     * @param isUnixSocket Whether the URI is a Unix socket
     * @return Response body as string
     */
    static std::string postJson(const std::string &uri, const QJsonObject &jsonObject, bool isUnixSocket = false);
};