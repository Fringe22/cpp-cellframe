#pragma once

#include "DapJsonValue.h"
#include <map>
#include <vector>
#include <string>

class DapJsonObject
{
public:
    using Container = std::map<std::string, DapJsonValue>;
    using iterator = Container::iterator;
    using const_iterator = Container::const_iterator;

    DapJsonObject() = default;

    DapJsonValue value(const std::string& key) const;
    DapJsonValue operator[](const std::string& key) const;

    void insert(const std::string& key, const DapJsonValue& val);
    void insert(const std::string& key, DapJsonValue&& val);

    void remove(const std::string& key);

    bool contains(const std::string& key) const;
    int size() const;
    bool isEmpty() const;
    std::vector<std::string> keys() const;

    iterator begin()             { return m_data.begin(); }
    iterator end()               { return m_data.end(); }
    const_iterator begin() const { return m_data.begin(); }
    const_iterator end() const   { return m_data.end(); }

    bool operator==(const DapJsonObject& other) const;
    bool operator!=(const DapJsonObject& other) const;

private:
    Container m_data;
};
