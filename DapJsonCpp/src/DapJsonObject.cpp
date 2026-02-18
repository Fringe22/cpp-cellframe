#include "DapJsonCpp/DapJsonObject.h"

DapJsonValue DapJsonObject::value(const std::string& key) const
{
    auto it = m_data.find(key);
    if(it != m_data.end())
        return it->second;
    return DapJsonValue();
}

DapJsonValue DapJsonObject::operator[](const std::string& key) const
{
    return value(key);
}

void DapJsonObject::insert(const std::string& key, const DapJsonValue& val)
{
    m_data.insert_or_assign(key, val);
}

void DapJsonObject::insert(const std::string& key, DapJsonValue&& val)
{
    m_data.insert_or_assign(key, std::move(val));
}

void DapJsonObject::remove(const std::string& key)
{
    m_data.erase(key);
}

bool DapJsonObject::contains(const std::string& key) const
{
    return m_data.find(key) != m_data.end();
}

int DapJsonObject::size() const
{
    return static_cast<int>(m_data.size());
}

bool DapJsonObject::isEmpty() const
{
    return m_data.empty();
}

std::vector<std::string> DapJsonObject::keys() const
{
    std::vector<std::string> result;
    result.reserve(m_data.size());
    for(const auto& [k, v] : m_data)
        result.push_back(k);
    return result;
}

bool DapJsonObject::operator==(const DapJsonObject& other) const
{
    return m_data == other.m_data;
}

bool DapJsonObject::operator!=(const DapJsonObject& other) const
{
    return m_data != other.m_data;
}
