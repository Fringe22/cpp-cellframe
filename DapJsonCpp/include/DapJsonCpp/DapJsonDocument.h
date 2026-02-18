#pragma once

#include "DapJsonObject.h"
#include "DapJsonArray.h"
#include <string>

class DapJsonDocument
{
public:
    DapJsonDocument();
    explicit DapJsonDocument(const DapJsonValue& root);
    explicit DapJsonDocument(DapJsonValue&& root);
    explicit DapJsonDocument(const DapJsonObject& obj);
    explicit DapJsonDocument(const DapJsonArray& arr);

    static DapJsonDocument fromJson(const std::string& json);
    static DapJsonDocument fromJson(const char* data, size_t len);

    std::string toJson(bool pretty = false) const;

    DapJsonObject object() const;
    DapJsonArray array() const;
    DapJsonValue root() const;

    bool isObject() const;
    bool isArray() const;
    bool isNull() const;

    bool hasError() const;
    std::string errorString() const;

private:
    DapJsonValue m_root;
    std::string m_error;
};
