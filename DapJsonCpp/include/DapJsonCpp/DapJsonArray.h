#pragma once

#include "DapJsonValue.h"
#include <vector>

class DapJsonArray
{
public:
    using Container = std::vector<DapJsonValue>;
    using iterator = Container::iterator;
    using const_iterator = Container::const_iterator;

    DapJsonArray() = default;

    DapJsonValue at(int index) const;
    DapJsonValue operator[](int index) const;

    void append(const DapJsonValue& val);
    void append(DapJsonValue&& val);

    int size() const;
    bool isEmpty() const;

    iterator begin()             { return m_data.begin(); }
    iterator end()               { return m_data.end(); }
    const_iterator begin() const { return m_data.begin(); }
    const_iterator end() const   { return m_data.end(); }

    bool operator==(const DapJsonArray& other) const;
    bool operator!=(const DapJsonArray& other) const;

private:
    Container m_data;
};
