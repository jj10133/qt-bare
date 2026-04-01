import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import BareKit 1.0

ApplicationWindow {
    id: root
    visible: true
    width: 700
    height: 460
    title: "Bare JS + Qt"
    color: "#1e1e2e"

    // ── Lifecycle ─────────────────────────────────────────────────────────────
    // Mirror bare-ios behaviour — suspend when minimized, resume when restored
    onVisibilityChanged: (v) => {
        if (v === Window.Minimized) bare.suspend(5000)
        else if (v === Window.Windowed || v === Window.Maximized) bare.resume()
    }

    // ── BareWorker ────────────────────────────────────────────────────────────
    BareWorker {
        id: bare
        jsPath: jsDir + "/app.js"   // switch to app.bundle for production

        onReceived: (data) => {
            // Try parse as JSON (console.log forwarding + structured messages)
            let parsed
            try { parsed = JSON.parse(data) } catch (_) { parsed = null }

            if (parsed && parsed.type === 'console') {
                const colors = {
                    log:   "#a6e3a1",
                    info:  "#89b4fa",
                    warn:  "#f9e2af",
                    error: "#f38ba8"
                }
                appendLog("[js:" + parsed.level + "]", parsed.text,
                          colors[parsed.level] || "#cdd6f4")
            } else {
                appendLog("[js]", data, "#a6e3a1")
            }
        }

        onReadyChanged: {
            if (ready) {
                statusLabel.text = "🟢  JS runtime ready"
                statusLabel.color = "#a6e3a1"
            }
        }

        onError: (msg) => {
            statusLabel.text = "🔴  " + msg
            statusLabel.color = "#f38ba8"
            appendLog("[error]", msg, "#f38ba8")
        }

        Component.onCompleted: bare.start()
    }

    // ── Helper ────────────────────────────────────────────────────────────────
    function appendLog(prefix, text, color) {
        logModel.append({ prefix, text, color })
        logView.positionViewAtEnd()
    }

    // ── Layout ────────────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Label {
            id: statusLabel
            text: "⏳  Starting Bare JS runtime..."
            color: "#cba6f7"
            font.bold: true
        }

        ListView {
            id: logView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: ListModel { id: logModel }
            delegate: Row {
                width: logView.width
                spacing: 6
                leftPadding: 8
                Text {
                    text: model.prefix
                    color: model.color
                    font.family: "Monospace"
                    font.pixelSize: 13
                    font.bold: true
                }
                Text {
                    text: model.text
                    color: "#cdd6f4"
                    font.family: "Monospace"
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                    width: logView.width - 120
                }
            }
            ScrollBar.vertical: ScrollBar {}
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TextField {
                id: inputField
                Layout.fillWidth: true
                placeholderText: "Type a message for BareKit.IPC..."
                color: "#cdd6f4"
                background: Rectangle { color: "#313244"; radius: 4 }
                enabled: bare.ready
                Keys.onReturnPressed: sendBtn.clicked()
            }
            Button {
                id: sendBtn
                text: "Send"
                enabled: bare.ready && inputField.text.length > 0
                onClicked: {
                    appendLog("[qt]", inputField.text, "#89b4fa")
                    bare.send(inputField.text)
                    inputField.text = ""
                }
            }
        }
    }
}
