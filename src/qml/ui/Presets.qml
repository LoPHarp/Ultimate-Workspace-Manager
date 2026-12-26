import QtQuick
import Uwm.Core

// The microphone presets as chips that wrap; the recommended ones carry a star.
Flow {
    spacing: 6
    Repeater {
        model: App.audio.presets
        Btn {
            required property var modelData
            small: true
            ico: ["discord", "telegram", "studio", "noisy"].indexOf(modelData.id) >= 0 ? "star" : ""
            text: Theme.t(modelData.name)
            kind: App.audio.preset === modelData.id ? "primary" : "normal"
            hint: modelData.id === "discord" || modelData.id === "telegram" || modelData.id === "studio" || modelData.id === "noisy" ? Theme.t("Рекомендуемый пресет") : ""
            onClicked: App.audio.usePreset(modelData.id)
        }
    }
}
