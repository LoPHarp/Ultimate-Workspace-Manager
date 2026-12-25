import QtQuick
import QtQuick.Controls.Basic

ListView {
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    reuseItems: true
    cacheBuffer: 400
    ScrollBar.vertical: Bar {}
}
