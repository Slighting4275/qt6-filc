import QtQml

QtObject {
    property int inputValue: 21
    readonly property int outputValue: doubleValue(inputValue)

    function doubleValue(value: int): int {
        return value * 2
    }
}
