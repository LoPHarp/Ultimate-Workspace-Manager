import QtQuick
import Uwm.Core

Window {
    property bool startHidden: false
    visible: true; width: 800; height: 600
    color: Theme.bg
    Text { text: Theme.t("Профили"); color: Theme.accentText }
}
