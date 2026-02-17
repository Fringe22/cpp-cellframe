#include "DapExpConvert.h"
#include "DapCoin.h"
#include <algorithm>
#include <cstdio>

bool DapExpConvert::isExp(const std::string& str)
{
    auto ePos = str.find('e');
    if(ePos == std::string::npos)
        return false;

    // Ensure only one 'e'
    if(str.find('e', ePos + 1) != std::string::npos)
        return false;

    std::string mantissa = str.substr(0, ePos);
    std::string exponent = str.substr(ePos + 1);

    // Check exponent: must start with '+' or '-' followed by digits
    if(exponent.empty())
        return false;

    char digit = exponent[0];
    std::string expSize = exponent.substr(1);

    if(!(digit == '+' || digit == '-'))
        return false;
    if(!containsOnlyDigits(expSize))
        return false;

    // Check mantissa
    auto dotPos = mantissa.find('.');
    if(dotPos == std::string::npos)
    {
        if(!containsOnlyDigits(mantissa))
            return false;
    }
    else
    {
        // Remove dot and check remaining chars are all digits
        std::string withoutDot = mantissa;
        withoutDot.erase(dotPos, 1);
        // Ensure no second dot
        if(withoutDot.find('.') != std::string::npos)
            return false;
        if(!containsOnlyDigits(withoutDot))
            return false;
    }
    return true;
}

bool DapExpConvert::isDatoshi(const std::string &str)
{
    if(str.empty() || str[0] == '0')
        return false;
    return containsOnlyDigits(str);
}

std::string DapExpConvert::expToFixed(const std::string& src)
{
    if(!isExp(src))
        return src;

    // Find mantissa & exponent
    auto ePos = src.find('e');
    std::string mantissa = src.substr(0, ePos);
    std::string exponent = src.substr(ePos + 1);

    int sign = exponent[0] == '+' ? +1 : exponent[0] == '-' ? -1 : 0;
    int expSize = std::stoi(exponent.substr(1));

    int dotLeftCount;
    int dotRightCount = 0;
    auto dotPos = mantissa.find('.');
    if(dotPos == std::string::npos)
    {
        dotLeftCount = static_cast<int>(mantissa.length());
    }
    else
    {
        dotLeftCount = static_cast<int>(dotPos);
        dotRightCount = static_cast<int>(mantissa.length()) - dotLeftCount - 1;
    }

    // Generate result: remove dot first
    std::string result = mantissa;
    auto rDotPos = result.find('.');
    if(rDotPos != std::string::npos)
    {
        result.erase(rDotPos, 1);
    }

    if(sign > 0)
    {
        if(dotRightCount > expSize)
        {
            result.insert(dotLeftCount + expSize, 1, '.');
        }
        else
        {
            for(int i = 0; i < expSize - dotRightCount; i++)
                result += '0';
            result += ".0";
        }
    }
    else
    {
        if(dotLeftCount > expSize)
        {
            result.insert(dotLeftCount - expSize, 1, '.');
        }
        else
        {
            for(int i = 0; i < expSize - dotLeftCount; i++)
                result.insert(0, 1, '0');
            result.insert(0, "0.");
        }
    }

    result = removeNulls(result);
    result = setLimitSymbols(result, 18);

    return result;
}

std::string DapExpConvert::datoshiToCoins(const std::string& datoshi)
{
    Dap::Coin result;
    result.fromDatoshi(datoshi);
    return result.toCoinsString();
}

std::string DapExpConvert::coinsToDatoshi(const std::string& coins)
{
    const int exponent = 18;

    std::string src = DapExpConvert::expToFixed(coins);

    auto dotPos = src.find('.');
    int dotLeftCount = (dotPos != std::string::npos)
                       ? static_cast<int>(dotPos)
                       : static_cast<int>(src.length());
    int dotRightCount = (dotPos != std::string::npos)
                        ? static_cast<int>(src.length()) - dotLeftCount - 1
                        : 0;

    // Remove dot
    std::string result = src;
    auto rDotPos = result.find('.');
    if(rDotPos != std::string::npos)
    {
        result.erase(rDotPos, 1);
    }

    if(dotRightCount > exponent)
    {
        result.insert(dotLeftCount + exponent, 1, '.');
    }
    else
    {
        for(int i = 0; i < exponent - dotRightCount; i++)
            result += '0';
        result += ".0";
    }

    result = removeNulls(result);
    result = setLimitSymbols(result, 18);

    return result;
}

std::string DapExpConvert::removeNulls(const std::string &src)
{
    std::string result = src;

    // Front: remove leading zeros (but keep "0.")
    while(result.size() > 1 && result[0] == '0' && result[1] != '.')
    {
        result.erase(0, 1);
    }

    // End: remove trailing zeros after decimal point
    auto dotPos = result.find('.');
    if(dotPos != std::string::npos)
    {
        while(!result.empty() && result.back() == '0')
        {
            result.pop_back();
        }
        if(!result.empty() && result.back() == '.')
        {
            result.pop_back();
        }
    }

    return result;
}

std::string DapExpConvert::setLimitSymbols(const std::string &src, int count)
{
    auto dotPos = src.find('.');
    if(dotPos != std::string::npos)
    {
        std::string intPart = src.substr(0, dotPos);
        std::string fracPart = src.substr(dotPos + 1);
        if(static_cast<int>(fracPart.length()) > count)
        {
            return intPart + '.' + fracPart.substr(0, count);
        }
    }
    return src;
}

bool DapExpConvert::containsOnlyDigits(const std::string& str)
{
    if(str.empty())
        return false;
    return str.find_first_not_of("0123456789") == std::string::npos;
}
