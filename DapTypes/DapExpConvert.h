#ifndef DAPEXPCONVERT_H
#define DAPEXPCONVERT_H

#include <string>

/**
 * @brief Static utility class for exponential notation and datoshi/coins conversion
 */
class DapExpConvert
{
public:
    static bool isExp(const std::string &str);
    static bool isDatoshi(const std::string &str);
    static std::string expToFixed(const std::string &src);
    static std::string datoshiToCoins(const std::string &datoshi);
    static std::string coinsToDatoshi(const std::string &coins);

private:
    static std::string removeNulls(const std::string &src);
    static std::string setLimitSymbols(const std::string &src, int count);
    static bool containsOnlyDigits(const std::string &str);
};

#endif // DAPEXPCONVERT_H
