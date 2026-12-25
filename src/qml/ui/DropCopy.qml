import QtQuick

// Whoever drags keeps the original: some editors offer a move and cut the text out of themselves.
DropArea {
    onEntered: d => d.accept(Qt.CopyAction)
    onPositionChanged: d => d.accept(Qt.CopyAction)
    onDropped: d => d.accept(Qt.CopyAction)
}
