#include "DapJsonCpp/DapJsonValue.h"
#include "DapJsonCpp/DapJsonObject.h"
#include "DapJsonCpp/DapJsonArray.h"

#include <cmath>

DapJsonValue::DapJsonValue()
    : m_data(nullptr)
{
}

DapJsonValue::DapJsonValue(std::nullptr_t)
    : m_data(nullptr)
{
}

DapJsonValue::DapJsonValue(bool val)
    : m_data(val)
{
}

DapJsonValue::DapJsonValue(int val)
    : m_data(static_cast<int64_t>(val))
{
}

DapJsonValue::DapJsonValue(int64_t val)
    : m_data(val)
{
}

DapJsonValue::DapJsonValue(double val)
    : m_data(val)
{
}

DapJsonValue::DapJsonValue(const char* val)
    : m_data(std::string(val ? val : ""))
{
}

DapJsonValue::DapJsonValue(const std::string& val)
    : m_data(val)
{
}

DapJsonValue::DapJsonValue(std::string&& val)
    : m_data(std::move(val))
{
}

DapJsonValue::DapJsonValue(const DapJsonObject& obj)
    : m_data(std::make_shared<DapJsonObject>(obj))
{
}

DapJsonValue::DapJsonValue(DapJsonObject&& obj)
    : m_data(std::make_shared<DapJsonObject>(std::move(obj)))
{
}

DapJsonValue::DapJsonValue(const DapJsonArray& arr)
    : m_data(std::make_shared<DapJsonArray>(arr))
{
}

DapJsonValue::DapJsonValue(DapJsonArray&& arr)
    : m_data(std::make_shared<DapJsonArray>(std::move(arr)))
{
}

DapJsonValue& DapJsonValue::operator=(bool val)
{
    m_data = val;
    return *this;
}

DapJsonValue& DapJsonValue::operator=(int val)
{
    m_data = static_cast<int64_t>(val);
    return *this;
}

DapJsonValue& DapJsonValue::operator=(int64_t val)
{
    m_data = val;
    return *this;
}

DapJsonValue& DapJsonValue::operator=(double val)
{
    m_data = val;
    return *this;
}

DapJsonValue& DapJsonValue::operator=(const char* val)
{
    m_data = std::string(val ? val : "");
    return *this;
}

DapJsonValue& DapJsonValue::operator=(const std::string& val)
{
    m_data = val;
    return *this;
}

DapJsonValue& DapJsonValue::operator=(std::string&& val)
{
    m_data = std::move(val);
    return *this;
}

DapJsonValue& DapJsonValue::operator=(const DapJsonObject& obj)
{
    m_data = std::make_shared<DapJsonObject>(obj);
    return *this;
}

DapJsonValue& DapJsonValue::operator=(const DapJsonArray& arr)
{
    m_data = std::make_shared<DapJsonArray>(arr);
    return *this;
}

DapJsonValue::Type DapJsonValue::type() const
{
    return static_cast<Type>(m_data.index());
}

bool DapJsonValue::isNull() const   { return std::holds_alternative<std::nullptr_t>(m_data); }
bool DapJsonValue::isBool() const   { return std::holds_alternative<bool>(m_data); }
bool DapJsonValue::isInt() const    { return std::holds_alternative<int64_t>(m_data); }
bool DapJsonValue::isDouble() const { return std::holds_alternative<double>(m_data); }
bool DapJsonValue::isString() const { return std::holds_alternative<std::string>(m_data); }

bool DapJsonValue::isObject() const
{
    return std::holds_alternative<std::shared_ptr<DapJsonObject>>(m_data);
}

bool DapJsonValue::isArray() const
{
    return std::holds_alternative<std::shared_ptr<DapJsonArray>>(m_data);
}

std::string DapJsonValue::toString(const std::string& defaultValue) const
{
    if(auto* s = std::get_if<std::string>(&m_data))
        return *s;
    if(auto* i = std::get_if<int64_t>(&m_data))
        return std::to_string(*i);
    if(auto* d = std::get_if<double>(&m_data))
        return std::to_string(*d);
    if(auto* b = std::get_if<bool>(&m_data))
        return *b ? "true" : "false";
    return defaultValue;
}

int DapJsonValue::toInt(int defaultValue) const
{
    if(auto* i = std::get_if<int64_t>(&m_data))
        return static_cast<int>(*i);
    if(auto* d = std::get_if<double>(&m_data))
        return static_cast<int>(*d);
    if(auto* b = std::get_if<bool>(&m_data))
        return *b ? 1 : 0;
    return defaultValue;
}

int64_t DapJsonValue::toInt64(int64_t defaultValue) const
{
    if(auto* i = std::get_if<int64_t>(&m_data))
        return *i;
    if(auto* d = std::get_if<double>(&m_data))
        return static_cast<int64_t>(*d);
    if(auto* b = std::get_if<bool>(&m_data))
        return *b ? 1 : 0;
    return defaultValue;
}

double DapJsonValue::toDouble(double defaultValue) const
{
    if(auto* d = std::get_if<double>(&m_data))
        return *d;
    if(auto* i = std::get_if<int64_t>(&m_data))
        return static_cast<double>(*i);
    if(auto* b = std::get_if<bool>(&m_data))
        return *b ? 1.0 : 0.0;
    return defaultValue;
}

bool DapJsonValue::toBool(bool defaultValue) const
{
    if(auto* b = std::get_if<bool>(&m_data))
        return *b;
    if(auto* i = std::get_if<int64_t>(&m_data))
        return *i != 0;
    if(auto* d = std::get_if<double>(&m_data))
        return *d != 0.0;
    if(auto* s = std::get_if<std::string>(&m_data))
        return !s->empty();
    return defaultValue;
}

DapJsonObject DapJsonValue::toObject() const
{
    if(auto* p = std::get_if<std::shared_ptr<DapJsonObject>>(&m_data))
    {
        if(*p)
            return **p;
    }
    return DapJsonObject();
}

DapJsonArray DapJsonValue::toArray() const
{
    if(auto* p = std::get_if<std::shared_ptr<DapJsonArray>>(&m_data))
    {
        if(*p)
            return **p;
    }
    return DapJsonArray();
}

bool DapJsonValue::operator==(const DapJsonValue& other) const
{
    return m_data == other.m_data;
}

bool DapJsonValue::operator!=(const DapJsonValue& other) const
{
    return m_data != other.m_data;
}
