#pragma once

#include <QObject>
#include <QTest>
#include "DapCoin.h"

class TestDapCoin : public QObject
{
    Q_OBJECT
private slots:
    // Constructors tests
    void testDefaultConstructor();
    void testStringConstructor();
    void testCopyConstructor();

    // Assignment operators
    void testAssignmentOperator();
    void testStringAssignment();
    void testDoubleAssignment();
    void testIntAssignment();
    void testExponentialNotation();

    // Arithmetic operators
    void testAddition();
    void testSubtraction();
    void testMultiplication();
    void testDivision();
    void testIntMultiplication();
    void testIntDivision();
    void testAdditionAssignment();

    // Comparison operators
    void testEqualityOperator();
    void testInequalityOperator();
    void testGreaterThanOperator();
    void testLessThanOperator();
    void testGreaterThanOrEqualOperator();
    void testLessThanOrEqualOperator();

    // String conversion
    void testToCoinsString();
    void testToDatoshiString();
    void testFromDatoshi();

    // Edge cases
    void testZeroOperations();
    void testLargeNumbers();
    void testInvalidInput();
};
