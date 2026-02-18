#include "DapCoin.h"
#include <DapLogCpp/DapLog.h>
#include <cstring>

#define LOG_TAG "DapCoin"

// Static regex definitions (compiled once)
const std::regex Dap::Coin::REGULAR_VALID_VALUE(R"((?=.*[0-9])(?:\d+|\d*\.\d+)$)");
const std::regex Dap::Coin::REGULAR_VALID_DATOSHI_VALUE(R"(^[1-9][0-9]*$)");

namespace Dap
{
    Coin::Coin()
        : m_value(uint256_0)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "Construct value = 0";
#endif
    }

    Coin::Coin(const uint256_t& other)
        : m_value(other)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "Construct (other uint256_t) value =" << this->toCoinsString();
#endif
    }

    Coin::Coin(const std::string& str)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "(str) value =" << str;
#endif
        if(str.find('.') != std::string::npos &&
           (str.find('+') == std::string::npos || str.find('e') == std::string::npos))
        {
            m_value = dap_uint256_scan_decimal(str.c_str());
        }
        else
        {
            m_value = dap_uint256_scan_uninteger(str.c_str());
        }
    }

    Coin::Coin(const Coin& other)
        : m_value(other.m_value)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "Construct (copy) value =" << other.toCoinsString();
#endif
    }

    Coin Coin::operator=(const Coin& other)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "Assignment other coin =" << other.toCoinsString();
#endif
        if(this != &other)
        {
            m_value = other.m_value;
        }
        return *this;
    }

    Coin Coin::operator=(const std::string& str)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "Assignment str =" << str;
#endif
        m_value = dap_uint256_scan_decimal(str.c_str());
        return *this;
    }

    Coin Coin::operator=(const double& dec_val)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "Assignment double =" << dec_val;
#endif
        if(dec_val < 0)
        {
            dapError() << "Value is not valid:" << dec_val;
            m_value = uint256_0;
        }
        else
        {
            std::string tmpVal = std::to_string(dec_val);
            m_value = dap_uint256_scan_decimal(tmpVal.c_str());
        }
        return *this;
    }

    Coin Coin::operator=(const int int_val)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "Assignment int =" << int_val;
#endif
        if(int_val < 0)
        {
            dapError() << "Value is not valid:" << int_val;
            m_value = uint256_0;
        }
        else
        {
            std::string tmpVal = std::to_string(int_val) + ".0";
            m_value = dap_uint256_scan_decimal(tmpVal.c_str());
        }
        return *this;
    }

    Coin Coin::operator+(const Coin& other) const
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "the addition operation:" << this->toCoinsString() << "+" << other.toCoinsString();
#endif
        uint256_t result;
        SUM_256_256(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator-(const Coin& other) const
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "the subtraction operation:" << this->toCoinsString() << "-" << other.toCoinsString();
#endif
        uint256_t result;
        if(*this < other)
        {
            dapError() << "There is no support for negative numbers, the result is zero.";
            return uint256_0;
        }
        SUBTRACT_256_256(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator*(const Coin& other) const
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "the multiplication operation:" << this->toCoinsString() << "*" << other.toCoinsString();
#endif
        uint256_t result;
        MULT_256_COIN(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator/(const Coin& other) const
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "the division operation:" << this->toCoinsString() << "/" << other.toCoinsString();
#endif
        if(other == uint256_0)
        {
            dapError() << "An attempt to divide by zero.";
            return uint256_0;
        }
        uint256_t result;
        DIV_256_COIN(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator*(const int int_val) const
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "the multiplication (int) operation:" << this->toCoinsString() << "*" << int_val;
#endif
        uint256_t result;
        if(int_val < 0)
        {
            dapError() << "Value is not valid:" << int_val;
            result = uint256_0;
        }
        else
        {
            std::string tmpVal = std::to_string(int_val) + ".0";
            uint256_t tmpValUint = dap_uint256_scan_decimal(tmpVal.c_str());
            MULT_256_COIN(m_value, tmpValUint, &result);
        }
        return std::move(result);
    }

    Coin Coin::operator/(const int int_val) const
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "the division (int) operation:" << this->toCoinsString() << "/" << int_val;
#endif
        uint256_t result;
        if(int_val <= 0)
        {
            dapError() << "Value is not valid:" << int_val;
            result = uint256_0;
        }
        else
        {
            std::string tmpVal = std::to_string(int_val) + ".0";
            uint256_t tmpValUint = dap_uint256_scan_decimal(tmpVal.c_str());
            DIV_256_COIN(m_value, tmpValUint, &result);
        }
        return std::move(result);
    }

    Coin Coin::operator+=(const Coin& other)
    {
#ifdef IS_DEBUG_COIN
        dapDebug() << "addition and assignment operation:" << this->toCoinsString() << "+=" << other.toCoinsString();
#endif
        SUM_256_256(m_value, other.m_value, &m_value);
        return *this;
    }

    bool Coin::operator==(const Coin& other) const
    {
        return compare256(m_value, other.m_value) == 0;
    }

    bool Coin::operator!=(const Coin& other) const
    {
        return compare256(m_value, other.m_value) != 0;
    }

    bool Coin::operator>=(const Coin& other) const
    {
        return compare256(m_value, other.m_value) >= 0;
    }

    bool Coin::operator<=(const Coin& other) const
    {
        return compare256(m_value, other.m_value) <= 0;
    }

    bool Coin::operator>(const Coin& other) const
    {
        return compare256(m_value, other.m_value) > 0;
    }

    bool Coin::operator<(const Coin& other) const
    {
        return compare256(m_value, other.m_value) < 0;
    }

    std::string Coin::toCoinsString() const
    {
        const char* result = dap_uint256_decimal_to_char(m_value);
        return result ? std::string(result) : std::string("0.0");
    }

    std::string Coin::toDatoshiString() const
    {
        const char* result = dap_uint256_uninteger_to_char(m_value);
        return result ? std::string(result) : std::string("0");
    }

    bool Coin::isValid(const std::string& str) const
    {
        if(str.size() > 72)
        {
            return false;
        }
        return std::regex_search(str, REGULAR_VALID_VALUE);
    }

    std::ostream& operator<<(std::ostream& os, const Coin& v)
    {
        os << v.toCoinsString() << " " << v.toDatoshiString();
        return os;
    }

    void Coin::fromDatoshi(const std::string& datoshi)
    {
        if(datoshi.empty())
        {
            dapWarning() << "datoshi is empty";
            return;
        }
        if(!std::regex_search(datoshi, REGULAR_VALID_DATOSHI_VALUE))
        {
            dapWarning() << "Value is not valid. datoshi:" << datoshi;
            return;
        }
        m_value = dap_uint256_scan_uninteger(datoshi.c_str());
    }
}
