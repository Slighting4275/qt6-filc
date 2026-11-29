#pragma once

#include <QProperty>

struct Record
{
    QProperty<int> inputValue{21};
    QProperty<int> outputValue{[this] { return doubleValue(inputValue.value()); }};

    static int doubleValue(int value) { return value * 2; }
};
