import QtQuick
import QtQml.Models

Rectangle {
    id: root
    width: 200
    height: 100
    color: "#306b65"

    property int inputValue: 21
    readonly property int outputValue: inputValue * 2
    readonly property bool hasModelItem: objectModel.count === 1 && objectModel.get(0) != null

    ObjectModel {
        id: objectModel
        Item {}
    }

    Rectangle {
        objectName: "animated"
        width: 10
        height: 10
        y: 30
        x: root.outputValue
        color: "white"
        Behavior on x {
            NumberAnimation { duration: 100 }
        }
    }

    Text {
        anchors.centerIn: parent
        color: "white"
        text: "Qt on Fil-C " + root.outputValue
    }
}
