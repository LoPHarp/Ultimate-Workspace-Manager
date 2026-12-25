import QtQuick
import QtQuick.Dialogs
import QtCore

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
        FolderDialog { title: b.text; currentFolder: b.current ? "file://" + b.current : ""; onAccepted: b.chosen(selectedFolder) }
    }
    Component {
        id: fileDialog
        FileDialog {
            fileMode: b.save ? FileDialog.SaveFile : FileDialog.OpenFile
            title: b.text
            nameFilters: b.filters.length ? b.filters : [Theme.t("Все файлы") + " (*)"]
            defaultSuffix: b.suffix
            currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
            selectedFile: b.save && b.fileName ? StandardPaths.writableLocation(StandardPaths.DocumentsLocation) + "/" + b.fileName : ""
            onAccepted: b.chosen(selectedFile)
        }
    }
}
