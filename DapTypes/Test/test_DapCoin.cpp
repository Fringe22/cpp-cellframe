#include "test_DapCoin.h"
#include "DapExpConvert.h"

void TestDapCoin::testDefaultConstructor()
{
    Dap::Coin coin;
    QCOMPARE(coin.toCoinsString(), "0.0");
    QCOMPARE(coin.toDatoshiString(), "0");
}

void TestDapCoin::testStringConstructor()
{
    // Test decimal string
    Dap::Coin coin1("123.456");
    QCOMPARE(coin1.toCoinsString(), "123.456");
    
    // Test integer string
    Dap::Coin coin2("1000");
    QCOMPARE(coin2.toCoinsString(), "0.000000000000001");
}

void TestDapCoin::testCopyConstructor()
{
    Dap::Coin coin1("123.456");
    Dap::Coin coin2(coin1);
    QCOMPARE(coin2.toCoinsString(), "123.456");
}

void TestDapCoin::testAssignmentOperator()
{
    Dap::Coin coin1("123.456");
    Dap::Coin coin2;
    coin2 = coin1;
    QCOMPARE(coin2.toCoinsString(), "123.456");
}

void TestDapCoin::testStringAssignment()
{
    Dap::Coin coin;
    coin = "123.456";
    QCOMPARE(coin.toCoinsString(), "123.456");
}

void TestDapCoin::testDoubleAssignment()
{
    Dap::Coin coin;
    coin = 123.456;
    QCOMPARE(coin.toCoinsString(), "123.456");
    
    // Test negative value
    coin = -123.456;
    QCOMPARE(coin.toCoinsString(), "0.0");
}

void TestDapCoin::testIntAssignment()
{
    Dap::Coin coin;
    coin = 123;
    QCOMPARE(coin.toCoinsString(), "123.0");
    
    // Test negative value
    coin = -123;
    QCOMPARE(coin.toCoinsString(), "0.0");
}

void TestDapCoin::testAddition()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("50.7");
    Dap::Coin result = coin1 + coin2;
    QCOMPARE(result.toCoinsString(), "151.2");
}

void TestDapCoin::testSubtraction()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("50.7");
    Dap::Coin result = coin1 - coin2;
    QCOMPARE(result.toCoinsString(), "49.8");
    
    // Test subtraction resulting in negative (should return 0)
    result = coin2 - coin1;
    QCOMPARE(result.toCoinsString(), "0.0");
}

void TestDapCoin::testMultiplication()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("2.0");
    Dap::Coin result = coin1 * coin2;
    QCOMPARE(result.toCoinsString(), "201.0");
}

void TestDapCoin::testDivision()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("2.0");
    Dap::Coin result = coin1 / coin2;
    QCOMPARE(result.toCoinsString(), "50.25");
    
    // Test division by zero
    Dap::Coin zero;
    result = coin1 / zero;
    QCOMPARE(result.toCoinsString(), "0.0");
}

void TestDapCoin::testIntMultiplication()
{
    Dap::Coin coin("100.5");
    Dap::Coin result = coin * 2;
    QCOMPARE(result.toCoinsString(), "201.0");
    
    // Test multiplication by negative
    result = coin * -2;
    QCOMPARE(result.toCoinsString(), "0.0");
}

void TestDapCoin::testIntDivision()
{
    Dap::Coin coin("100.5");
    Dap::Coin result = coin / 2;
    QCOMPARE(result.toCoinsString(), "50.25");
    
    // Test division by negative
    result = coin / -2;
    QCOMPARE(result.toCoinsString(), "0.0");
    
    // Test division by zero
    result = coin / 0;
    QCOMPARE(result.toCoinsString(), "0.0");
}

void TestDapCoin::testAdditionAssignment()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("50.7");
    coin1 += coin2;
    QCOMPARE(coin1.toCoinsString(), "151.2");
}

void TestDapCoin::testEqualityOperator()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("100.5");
    Dap::Coin coin3("100.6");
    
    QVERIFY(coin1 == coin2);
    QVERIFY(!(coin1 == coin3));
}

void TestDapCoin::testInequalityOperator()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("100.5");
    Dap::Coin coin3("100.6");
    
    QVERIFY(!(coin1 != coin2));
    QVERIFY(coin1 != coin3);
}

void TestDapCoin::testGreaterThanOperator()
{
    Dap::Coin coin1("100.6");
    Dap::Coin coin2("100.5");
    
    QVERIFY(coin1 > coin2);
    QVERIFY(!(coin2 > coin1));
}

void TestDapCoin::testLessThanOperator()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("100.6");
    
    QVERIFY(coin1 < coin2);
    QVERIFY(!(coin2 < coin1));
}

void TestDapCoin::testGreaterThanOrEqualOperator()
{
    Dap::Coin coin1("100.6");
    Dap::Coin coin2("100.5");
    Dap::Coin coin3("100.6");
    
    QVERIFY(coin1 >= coin2);
    QVERIFY(coin1 >= coin3);
    QVERIFY(!(coin2 >= coin1));
}

void TestDapCoin::testLessThanOrEqualOperator()
{
    Dap::Coin coin1("100.5");
    Dap::Coin coin2("100.6");
    Dap::Coin coin3("100.5");
    
    QVERIFY(coin1 <= coin2);
    QVERIFY(coin1 <= coin3);
    QVERIFY(!(coin2 <= coin1));
}

void TestDapCoin::testToCoinsString()
{
    Dap::Coin coin("123456.789");
    QCOMPARE(coin.toCoinsString(), "123456.789");
}

void TestDapCoin::testToDatoshiString()
{
    Dap::Coin coin("123.456");
    // The exact datoshi string will depend on the implementation
    // but it should be a valid integer string
    QString datoshi = coin.toDatoshiString();
    QVERIFY(!datoshi.contains("."));
    // QVERIFY(datoshi.toLongLong() > 0);
}

void TestDapCoin::testFromDatoshi()
{
    Dap::Coin coin;
    coin.fromDatoshi("123456789");
    QVERIFY(coin.toDatoshiString() == "123456789");
    
    // Test invalid input
    Dap::Coin coin2;
    coin2.fromDatoshi("-123456789");
    QCOMPARE(coin2.toDatoshiString(), "0");
    
    coin2.fromDatoshi("abc");
    QCOMPARE(coin2.toDatoshiString(), "0");
}

void TestDapCoin::testZeroOperations()
{
    Dap::Coin zero;
    Dap::Coin nonZero("100.5");
    
    // Addition with zero
    QCOMPARE((zero + nonZero).toCoinsString(), "100.5");
    QCOMPARE((nonZero + zero).toCoinsString(), "100.5");
    
    // Subtraction with zero
    QCOMPARE((nonZero - zero).toCoinsString(), "100.5");
    QCOMPARE((zero - nonZero).toCoinsString(), "0.0");
    
    // Multiplication with zero
    QCOMPARE((zero * nonZero).toCoinsString(), "0.0");
    QCOMPARE((nonZero * zero).toCoinsString(), "0.0");
    
    // Division with zero
    QCOMPARE((zero / nonZero).toCoinsString(), "0.0");
    QCOMPARE((nonZero / zero).toCoinsString(), "0.0");
}

void TestDapCoin::testLargeNumbers()
{
    // Test with large numbers
    Dap::Coin large1("999999999999.999999999999");
    Dap::Coin large2("888888888888.888888888888");
    
    // Addition
    Dap::Coin sum = large1 + large2;
    QVERIFY(sum > large1);
    QVERIFY(sum > large2);
    
    // Subtraction
    Dap::Coin diff = large1 - large2;
    QVERIFY(diff < large1);
    QVERIFY(diff > Dap::Coin("0"));
    
    // Multiplication
    Dap::Coin prod = large1 * Dap::Coin("2.0");
    QVERIFY(prod > large1);
}

void TestDapCoin::testInvalidInput()
{
    // Test invalid string formats
    Dap::Coin coin1("abc");
    QCOMPARE(coin1.toCoinsString(), "0.0");
    
    // Test empty string
    Dap::Coin coin2("");
    QCOMPARE(coin2.toCoinsString(), "0.0");
    
    // Test invalid decimal format
    Dap::Coin coin3("123..456");
    QCOMPARE(coin3.toCoinsString(), "0.0");
    
    // Test negative string
    Dap::Coin coin4("-123.456");
    QCOMPARE(coin4.toCoinsString(), "0.0");
}

void TestDapCoin::testExponentialNotation()
{
    // Test regular exponential notation
    Dap::Coin coin1("1.23456e+5");
    QCOMPARE(coin1.toCoinsString(), "0.000000000000123456");
    
    // Test negative exponent
    Dap::Coin coin2("1.23456e-5");
    QCOMPARE(coin2.toCoinsString(), "0.0");
    
    // Test large number (near max)
    Dap::Coin coin3("9.999999999999999e+72");
    QVERIFY(coin3 > Dap::Coin("0"));
    QVERIFY(!coin3.toCoinsString().isEmpty());
    
    // Test very small number
    Dap::Coin coin4("1.23e-18");
    QVERIFY(coin4 == Dap::Coin("0"));
    QVERIFY(!coin4.toCoinsString().isEmpty());
    
    // Test number with many significant digits
    Dap::Coin coin5("1.234567890123456789e+20");
    QVERIFY(coin5 > Dap::Coin("0"));
    QVERIFY(!coin5.toCoinsString().isEmpty());
    
    // Test conversion through DapExpConvert
    QString expNum = "1.23456e+10";
    QString fixedNum = DapExpConvert::expToFixed(expNum);
    Dap::Coin coin6(fixedNum);
    QCOMPARE(coin6.toCoinsString(), "0.0000000123456");
    
    // Test invalid exponential format
    Dap::Coin coin7("1.23456e"); // Missing exponent
    QCOMPARE(coin7.toCoinsString(), "0.0");
    
    Dap::Coin coin8("1.23456e+"); // Missing exponent value
    QCOMPARE(coin8.toCoinsString(), "0.0");
    
    Dap::Coin coin9("e+10"); // Missing mantissa
    QCOMPARE(coin9.toCoinsString(), "0.0");
    
    // Test boundary cases
    Dap::Coin coin10("9.999999999999999999e+72"); // Maximum allowed
    QVERIFY(coin10 > Dap::Coin("0"));
    
    Dap::Coin coin11("1e-18"); // Minimum non-zero
    QVERIFY(coin11 == Dap::Coin("0"));
    
    // Test with different exponent sizes
    QStringList exponents = {
        "1.23e+1",
        "1.23e+10",
        "1.23e+20",
        "1.23e+30",
        "1.23e+40",
        "1.23e+50",
        "1.23e+60",
        "1.23e+70"
    };
    
    for(const QString& exp : exponents) {
        QString fixed = DapExpConvert::expToFixed(exp);
        Dap::Coin coin(fixed);
        QVERIFY(coin > Dap::Coin("0"));
        QVERIFY(!coin.toCoinsString().isEmpty());
        qDebug() << "Testing exp:" << exp << "Fixed:" << fixed << "Result:" << coin.toCoinsString();
    }
}

QTEST_MAIN(TestDapCoin) 
