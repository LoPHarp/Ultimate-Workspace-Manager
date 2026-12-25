import QtQuick
import QtQuick.Controls.Basic

// Vertical scroll for a column of panels.
Flickable {
    id: f
    default property alias content: col.data
    property alias spacing: col.spacing
    contentWidth: width
    contentHeight: col.height
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    ScrollBar.vertical: Bar {}
    Column { id: col; width: f.width - (f.contentHeight > f.height ? 14 : 0); spacing: 14 }
}
