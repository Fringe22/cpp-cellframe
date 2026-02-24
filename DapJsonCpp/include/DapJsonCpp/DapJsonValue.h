#pragma once

#include <string>
#include <cstdint>
#include <memory>
#include <variant>
#include <type_traits>

class DapJsonObject;
class DapJsonArray;

class DapJsonValue
{
public:
    enum Type
    {
        Null,
        Bool,
        Int,
        Double,
        String,
        Object,
        Array
    };

    DapJsonValue();
    DapJsonValue(std::nullptr_t);
    DapJsonValue(bool val);
    DapJsonValue(int val);
    DapJsonValue(int64_t val);
    // On Linux GCC, int64_t = long but qlonglong = long long (distinct types).
    // Accept long long implicitly when it differs from int64_t.
    template<typename T, std::enable_if_t<
        std::is_same_v<T, long long> && !std::is_same_v<long long, int64_t>, int> = 0>
    DapJsonValue(T val) : DapJsonValue(static_cast<int64_t>(val)) {}
    DapJsonValue(double val);
    DapJsonValue(const char* val);
    DapJsonValue(const std::string& val);
    DapJsonValue(std::string&& val);
    DapJsonValue(const DapJsonObject& obj);
    DapJsonValue(DapJsonObject&& obj);
    DapJsonValue(const DapJsonArray& arr);
    DapJsonValue(DapJsonArray&& arr);

    DapJsonValue(const DapJsonValue& other) = default;
    DapJsonValue(DapJsonValue&& other) = default;
    DapJsonValue& operator=(const DapJsonValue& other) = default;
    DapJsonValue& operator=(DapJsonValue&& other) = default;

    DapJsonValue& operator=(bool val);
    DapJsonValue& operator=(int val);
    DapJsonValue& operator=(int64_t val);
    DapJsonValue& operator=(double val);
    DapJsonValue& operator=(const char* val);
    DapJsonValue& operator=(const std::string& val);
    DapJsonValue& operator=(std::string&& val);
    DapJsonValue& operator=(const DapJsonObject& obj);
    DapJsonValue& operator=(const DapJsonArray& arr);

    Type type() const;

    bool isNull() const;
    bool isBool() const;
    bool isInt() const;
    bool isDouble() const;
    bool isString() const;
    bool isObject() const;
    bool isArray() const;

    std::string toString(const std::string& defaultValue = {}) const;
    int toInt(int defaultValue = 0) const;
    int64_t toInt64(int64_t defaultValue = 0) const;
    double toDouble(double defaultValue = 0.0) const;
    bool toBool(bool defaultValue = false) const;
    DapJsonObject toObject() const;
    DapJsonArray toArray() const;

    bool operator==(const DapJsonValue& other) const;
    bool operator!=(const DapJsonValue& other) const;

private:
    using Storage = std::variant<
        std::nullptr_t,
        bool,
        int64_t,
        double,
        std::string,
        std::shared_ptr<DapJsonObject>,
        std::shared_ptr<DapJsonArray>
    >;

    Storage m_data;
};
