#include "DapJsonCpp/DapJsonArray.h"

DapJsonValue DapJsonArray::at(int index) const
{
    if(index >= 0 && index < static_cast<int>(m_data.size()))
        return m_data[static_cast<size_t>(index)];
    return DapJsonValue();
}

DapJsonValue DapJsonArray::operator[](int index) const
{
    return at(index);
}

void DapJsonArray::append(const DapJsonValue& val)
{
    m_data.push_back(val);
}

void DapJsonArray::append(DapJsonValue&& val)
{
    m_data.push_back(std::move(val));
}

int DapJsonArray::size() const
{
    return static_cast<int>(m_data.size());
}

bool DapJsonArray::isEmpty() const
{
    return m_data.empty();
}

bool DapJsonArray::operator==(const DapJsonArray& other) const
{
    return m_data == other.m_data;
}

bool DapJsonArray::operator!=(const DapJsonArray& other) const
{
    return m_data != other.m_data;
}
