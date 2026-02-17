#include "DapCoin.h"
#include <cstdio>
#include <cstring>

// Static regex definitions (compiled once)
const std::regex Dap::Coin::REGULAR_VALID_VALUE(R"((?=.*[0-9])(?:\d+|\d*\.\d+)$)");
const std::regex Dap::Coin::REGULAR_VALID_DATOSHI_VALUE(R"(^[1-9][0-9]*$)");

namespace Dap
{
    Coin::Coin()
        : m_value(uint256_0)
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] Construct value = 0\n");
#endif
    }

    Coin::Coin(const uint256_t& other)
        : m_value(other)
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] Construct (other uint256_t) value = %s\n",
                this->toCoinsString().c_str());
#endif
    }

    Coin::Coin(const std::string& str)
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] (str) value = %s\n", str.c_str());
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
        fprintf(stderr, "[Coin] Construct (copy) value = %s\n",
                other.toCoinsString().c_str());
#endif
    }

    Coin Coin::operator=(const Coin& other)
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] Assignment other coin = %s\n",
                other.toCoinsString().c_str());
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
        fprintf(stderr, "[Coin] Assignment str = %s\n", str.c_str());
#endif
        m_value = dap_uint256_scan_decimal(str.c_str());
        return *this;
    }

    Coin Coin::operator=(const double& dec_val)
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] Assignment double = %f\n", dec_val);
#endif
        if(dec_val < 0)
        {
            fprintf(stderr, "[Coin] Value is not valid: %f\n", dec_val);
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
        fprintf(stderr, "[Coin] Assignment int = %d\n", int_val);
#endif
        if(int_val < 0)
        {
            fprintf(stderr, "[Coin] Value is not valid: %d\n", int_val);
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
        fprintf(stderr, "[Coin] the addition operation: %s + %s\n",
                this->toCoinsString().c_str(), other.toCoinsString().c_str());
#endif
        uint256_t result;
        SUM_256_256(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator-(const Coin& other) const
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] the subtraction operation: %s - %s\n",
                this->toCoinsString().c_str(), other.toCoinsString().c_str());
#endif
        uint256_t result;
        if(*this < other)
        {
            fprintf(stderr, "[Coin] There is no support for negative numbers, the result is zero.\n");
            return uint256_0;
        }
        SUBTRACT_256_256(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator*(const Coin& other) const
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] the multiplication operation: %s * %s\n",
                this->toCoinsString().c_str(), other.toCoinsString().c_str());
#endif
        uint256_t result;
        MULT_256_COIN(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator/(const Coin& other) const
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] the division operation: %s / %s\n",
                this->toCoinsString().c_str(), other.toCoinsString().c_str());
#endif
        if(other == uint256_0)
        {
            fprintf(stderr, "[Coin] An attempt to divide by zero.\n");
            return uint256_0;
        }
        uint256_t result;
        DIV_256_COIN(m_value, other.m_value, &result);
        return std::move(result);
    }

    Coin Coin::operator*(const int int_val) const
    {
#ifdef IS_DEBUG_COIN
        fprintf(stderr, "[Coin] the multiplication (int) operation: %s * %d\n",
                this->toCoinsString().c_str(), int_val);
#endif
        uint256_t result;
        if(int_val < 0)
        {
            fprintf(stderr, "[Coin] Value is not valid: %d\n", int_val);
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
        fprintf(stderr, "[Coin] the division (int) operation: %s / %d\n",
                this->toCoinsString().c_str(), int_val);
#endif
        uint256_t result;
        if(int_val <= 0)
        {
            fprintf(stderr, "[Coin] Value is not valid: %d\n", int_val);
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
        fprintf(stderr, "[Coin] addition and assignment operation: %s += %s\n",
                this->toCoinsString().c_str(), other.toCoinsString().c_str());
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
            fprintf(stderr, "[Coin] WARNING: datoshi is empty\n");
            return;
        }
        if(!std::regex_search(datoshi, REGULAR_VALID_DATOSHI_VALUE))
        {
            fprintf(stderr, "[Coin] WARNING: Value is not valid. datoshi: %s\n", datoshi.c_str());
            return;
        }
        m_value = dap_uint256_scan_uninteger(datoshi.c_str());
    }
}
