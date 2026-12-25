import QtQuick
import QtQuick.Controls.Basic

// The scroll bar stands beside the rows, not on them.
ListView {
    id: rows
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    reuseItems: true
    cacheBuffer: 400
    ScrollBar.vertical: Bar { parent: rows.parent; x: rows.x + rows.width + 3; y: rows.y; height: rows.height }
}
