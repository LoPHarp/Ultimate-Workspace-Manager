import QtQuick
import QtQuick.Dialogs

// Button that asks for a folder or a file.
Btn {
    id: b
    property bool folder: true
    property bool save: false
    property string current
    property var filters: []
    property string suffix
    property string fileName
    signal chosen(url path)
    ico: folder ? "folder-open" : save ? "floppy-disk" : "file"
    onClicked: loader.active ? loader.item.open() : loader.active = true
    Loader {
        id: loader
        active: false
        sourceComponent: b.folder ? folderDialog : fileDialog
        onLoaded: item.open()
    }
    Component {
        id: folderDialog
        FolderDialog { currentFolder: b.current ? "file://" + b.current : ""; onAccepted: b.chosen(selectedFolder) }
    }
    Component {
        id: fileDialog
        FileDialog {
            fileMode: b.save ? FileDialog.SaveFile : FileDialog.OpenFile
            nameFilters: b.filters
            defaultSuffix: b.suffix
            selectedFile: b.save && b.fileName ? currentFolder + "/" + b.fileName : ""
            onAccepted: b.chosen(selectedFile)
        }
    }
}
