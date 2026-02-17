#pragma once

#include "dap_chain_common.h"
#include <iostream>
#include <string>
#include <regex>

namespace Dap
{
    class Coin
    {
    public:
        Coin();
        Coin(const uint256_t& other);
        Coin(const std::string& str);
        Coin(const Coin& other);

        Coin operator=(const Coin& other);
        Coin operator=(const std::string& str);
        Coin operator=(const double& dec_val);
        Coin operator=(const int other);

        Coin operator+(const Coin& other) const;
        Coin operator-(const Coin& other) const;
        Coin operator*(const Coin& other) const;
        Coin operator/(const Coin& other) const;
        Coin operator*(const int int_val) const;
        Coin operator/(const int int_val) const;
        Coin operator+=(const Coin& other);

        bool operator==(const Coin& other) const;
        bool operator!=(const Coin& other) const;
        bool operator>=(const Coin& other) const;
        bool operator<=(const Coin& other) const;
        bool operator>(const Coin& other) const;
        bool operator<(const Coin& other) const;

        void fromDatoshi(const std::string& datoshi);

        std::string toCoinsString() const;
        std::string toDatoshiString() const;

        uint256_t getUInt256() const { return m_value; }

    private:
        bool isValid(const std::string& str) const;

    private:
        uint256_t m_value;

        static const std::regex REGULAR_VALID_VALUE;
        static const std::regex REGULAR_VALID_DATOSHI_VALUE;
    };

    std::ostream& operator<<(std::ostream& os, const Coin& v);
}
