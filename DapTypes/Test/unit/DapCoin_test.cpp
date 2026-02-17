#include <QtTest/QtTest>
#include <QString>
#include <QStringList>
#include <string>
#include "DapCoin.h"
#include "DapExpConvert.h"

// Helper to convert std::string to QString for QCOMPARE
static inline QString S(const std::string &s) { return QString::fromStdString(s); }

/**
 * @brief Unit tests for Dap::Coin
 * Tests constructors, assignment, arithmetic, comparison, conversion, edge cases
 */
class DapCoinTest : public QObject
{
    Q_OBJECT

private slots:
    //═══════════════════════════════════════════════════════════════════════
    // CONSTRUCTORS
    //═══════════════════════════════════════════════════════════════════════

    void test_default_constructor()
    {
        Dap::Coin coin;
        QCOMPARE(S(coin.toCoinsString()), "0.0");
        QCOMPARE(S(coin.toDatoshiString()), "0");
    }

    void test_string_constructor()
    {
        Dap::Coin coin1("123.456");
        QCOMPARE(S(coin1.toCoinsString()), "123.456");

        // Integer string (interpreted as datoshi)
        Dap::Coin coin2("1000");
        QCOMPARE(S(coin2.toCoinsString()), "0.000000000000001");
    }

    void test_copy_constructor()
    {
        Dap::Coin coin1("123.456");
        Dap::Coin coin2(coin1);
        QCOMPARE(S(coin2.toCoinsString()), "123.456");
    }

    //═══════════════════════════════════════════════════════════════════════
    // ASSIGNMENT OPERATORS
    //═══════════════════════════════════════════════════════════════════════

    void test_assignment_operator()
    {
        Dap::Coin coin1("123.456");
        Dap::Coin coin2;
        coin2 = coin1;
        QCOMPARE(S(coin2.toCoinsString()), "123.456");
    }

    void test_string_assignment()
    {
        Dap::Coin coin;
        coin = std::string("123.456");
        QCOMPARE(S(coin.toCoinsString()), "123.456");
    }

    void test_double_assignment()
    {
        Dap::Coin coin;
        coin = 123.456;
        QCOMPARE(S(coin.toCoinsString()), "123.456");

        coin = -123.456;
        QCOMPARE(S(coin.toCoinsString()), "0.0");
    }

    void test_int_assignment()
    {
        Dap::Coin coin;
        coin = 123;
        QCOMPARE(S(coin.toCoinsString()), "123.0");

        coin = -123;
        QCOMPARE(S(coin.toCoinsString()), "0.0");
    }

    //═══════════════════════════════════════════════════════════════════════
    // ARITHMETIC OPERATORS
    //═══════════════════════════════════════════════════════════════════════

    void test_addition()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("50.7");
        Dap::Coin result = coin1 + coin2;
        QCOMPARE(S(result.toCoinsString()), "151.2");
    }

    void test_subtraction()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("50.7");
        Dap::Coin result = coin1 - coin2;
        QCOMPARE(S(result.toCoinsString()), "49.8");

        // Subtraction resulting in negative -> 0
        result = coin2 - coin1;
        QCOMPARE(S(result.toCoinsString()), "0.0");
    }

    void test_multiplication()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("2.0");
        Dap::Coin result = coin1 * coin2;
        QCOMPARE(S(result.toCoinsString()), "201.0");
    }

    void test_division()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("2.0");
        Dap::Coin result = coin1 / coin2;
        QCOMPARE(S(result.toCoinsString()), "50.25");

        // Division by zero
        Dap::Coin zero;
        result = coin1 / zero;
        QCOMPARE(S(result.toCoinsString()), "0.0");
    }

    void test_int_multiplication()
    {
        Dap::Coin coin("100.5");
        Dap::Coin result = coin * 2;
        QCOMPARE(S(result.toCoinsString()), "201.0");

        result = coin * -2;
        QCOMPARE(S(result.toCoinsString()), "0.0");
    }

    void test_int_division()
    {
        Dap::Coin coin("100.5");
        Dap::Coin result = coin / 2;
        QCOMPARE(S(result.toCoinsString()), "50.25");

        result = coin / -2;
        QCOMPARE(S(result.toCoinsString()), "0.0");

        result = coin / 0;
        QCOMPARE(S(result.toCoinsString()), "0.0");
    }

    void test_addition_assignment()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("50.7");
        coin1 += coin2;
        QCOMPARE(S(coin1.toCoinsString()), "151.2");
    }

    //═══════════════════════════════════════════════════════════════════════
    // COMPARISON OPERATORS
    //═══════════════════════════════════════════════════════════════════════

    void test_equality()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("100.5");
        Dap::Coin coin3("100.6");

        QVERIFY(coin1 == coin2);
        QVERIFY(!(coin1 == coin3));
    }

    void test_inequality()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("100.5");
        Dap::Coin coin3("100.6");

        QVERIFY(!(coin1 != coin2));
        QVERIFY(coin1 != coin3);
    }

    void test_greater_than()
    {
        Dap::Coin coin1("100.6");
        Dap::Coin coin2("100.5");

        QVERIFY(coin1 > coin2);
        QVERIFY(!(coin2 > coin1));
    }

    void test_less_than()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("100.6");

        QVERIFY(coin1 < coin2);
        QVERIFY(!(coin2 < coin1));
    }

    void test_greater_or_equal()
    {
        Dap::Coin coin1("100.6");
        Dap::Coin coin2("100.5");
        Dap::Coin coin3("100.6");

        QVERIFY(coin1 >= coin2);
        QVERIFY(coin1 >= coin3);
        QVERIFY(!(coin2 >= coin1));
    }

    void test_less_or_equal()
    {
        Dap::Coin coin1("100.5");
        Dap::Coin coin2("100.6");
        Dap::Coin coin3("100.5");

        QVERIFY(coin1 <= coin2);
        QVERIFY(coin1 <= coin3);
        QVERIFY(!(coin2 <= coin1));
    }

    //═══════════════════════════════════════════════════════════════════════
    // STRING CONVERSION
    //═══════════════════════════════════════════════════════════════════════

    void test_to_coins_string()
    {
        Dap::Coin coin("123456.789");
        QCOMPARE(S(coin.toCoinsString()), "123456.789");
    }

    void test_to_datoshi_string()
    {
        Dap::Coin coin("123.456");
        std::string datoshi = coin.toDatoshiString();
        QVERIFY(datoshi.find('.') == std::string::npos);
    }

    void test_from_datoshi()
    {
        Dap::Coin coin;
        coin.fromDatoshi("123456789");
        QVERIFY(coin.toDatoshiString() == "123456789");

        Dap::Coin coin2;
        coin2.fromDatoshi("-123456789");
        QCOMPARE(S(coin2.toDatoshiString()), "0");

        coin2.fromDatoshi("abc");
        QCOMPARE(S(coin2.toDatoshiString()), "0");
    }

    //═══════════════════════════════════════════════════════════════════════
    // EDGE CASES
    //═══════════════════════════════════════════════════════════════════════

    void test_zero_operations()
    {
        Dap::Coin zero;
        Dap::Coin nonZero("100.5");

        QCOMPARE(S((zero + nonZero).toCoinsString()), "100.5");
        QCOMPARE(S((nonZero + zero).toCoinsString()), "100.5");
        QCOMPARE(S((nonZero - zero).toCoinsString()), "100.5");
        QCOMPARE(S((zero - nonZero).toCoinsString()), "0.0");
        QCOMPARE(S((zero * nonZero).toCoinsString()), "0.0");
        QCOMPARE(S((nonZero * zero).toCoinsString()), "0.0");
        QCOMPARE(S((zero / nonZero).toCoinsString()), "0.0");
        QCOMPARE(S((nonZero / zero).toCoinsString()), "0.0");
    }

    void test_large_numbers()
    {
        Dap::Coin large1("999999999999.999999999999");
        Dap::Coin large2("888888888888.888888888888");

        Dap::Coin sum = large1 + large2;
        QVERIFY(sum > large1);
        QVERIFY(sum > large2);

        Dap::Coin diff = large1 - large2;
        QVERIFY(diff < large1);
        QVERIFY(diff > Dap::Coin("0"));

        Dap::Coin prod = large1 * Dap::Coin("2.0");
        QVERIFY(prod > large1);
    }

    void test_invalid_input()
    {
        Dap::Coin coin1("abc");
        QCOMPARE(S(coin1.toCoinsString()), "0.0");

        Dap::Coin coin2("");
        QCOMPARE(S(coin2.toCoinsString()), "0.0");

        Dap::Coin coin3("123..456");
        QCOMPARE(S(coin3.toCoinsString()), "0.0");

        Dap::Coin coin4("-123.456");
        QCOMPARE(S(coin4.toCoinsString()), "0.0");
    }

    //═══════════════════════════════════════════════════════════════════════
    // EXPONENTIAL NOTATION
    //═══════════════════════════════════════════════════════════════════════

    void test_exponential_notation()
    {
        Dap::Coin coin1("1.23456e+5");
        QCOMPARE(S(coin1.toCoinsString()), "0.000000000000123456");

        Dap::Coin coin2("1.23456e-5");
        QCOMPARE(S(coin2.toCoinsString()), "0.0");

        Dap::Coin coin3("9.999999999999999e+72");
        QVERIFY(coin3 > Dap::Coin("0"));
        QVERIFY(!coin3.toCoinsString().empty());

        Dap::Coin coin4("1.23e-18");
        QVERIFY(coin4 == Dap::Coin("0"));
        QVERIFY(!coin4.toCoinsString().empty());

        Dap::Coin coin5("1.234567890123456789e+20");
        QVERIFY(coin5 > Dap::Coin("0"));
        QVERIFY(!coin5.toCoinsString().empty());
    }

    void test_exponential_via_converter()
    {
        std::string expNum = "1.23456e+10";
        std::string fixedNum = DapExpConvert::expToFixed(expNum);
        Dap::Coin coin(fixedNum);
        QCOMPARE(S(coin.toCoinsString()), "0.0000000123456");
    }

    void test_exponential_invalid_formats()
    {
        Dap::Coin coin7("1.23456e");
        QCOMPARE(S(coin7.toCoinsString()), "0.0");

        Dap::Coin coin8("1.23456e+");
        QCOMPARE(S(coin8.toCoinsString()), "0.0");

        Dap::Coin coin9("e+10");
        QCOMPARE(S(coin9.toCoinsString()), "0.0");
    }

    void test_exponential_boundary()
    {
        Dap::Coin coin10("9.999999999999999999e+72");
        QVERIFY(coin10 > Dap::Coin("0"));

        Dap::Coin coin11("1e-18");
        QVERIFY(coin11 == Dap::Coin("0"));
    }

    void test_exponential_range()
    {
        std::vector<std::string> exponents =
        {
            "1.23e+1", "1.23e+10", "1.23e+20", "1.23e+30",
            "1.23e+40", "1.23e+50", "1.23e+60", "1.23e+70"
        };

        for(const auto& exp : exponents)
        {
            std::string fixed = DapExpConvert::expToFixed(exp);
            Dap::Coin coin(fixed);
            QVERIFY(coin > Dap::Coin("0"));
            QVERIFY(!coin.toCoinsString().empty());
        }
    }
};

QTEST_MAIN(DapCoinTest)
#include "DapCoin_test.moc"
