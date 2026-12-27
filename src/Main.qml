import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 416
    height: 614
    minimumWidth: 320
    minimumHeight: 470
    visible: true
    title: "Sumly"
    color: theme.background
    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rtl: Qt.locale(translator.language).textDirection === Qt.RightToLeft
    readonly property int mode: backend.mode
    onModeChanged: if (help.visible) help.close()
    readonly property bool converting: mode === 2
    readonly property int base: theme.textSize
    readonly property color fg: theme.foreground
    readonly property color accent: theme.accent
    readonly property color paper: theme.background
    readonly property color muted: mix(fg, 0.72)
    readonly property color ink: readable(accent, mix(accent,0.17))
    readonly property color clearInk: readable(theme.colors.red || fg, mix(fg,0.055))
    function linear(v: real): real {
        return v <= 0.04045 ? v/12.92 : Math.pow((v+0.055)/1.055,2.4)
    }
    function luminance(c: color): real {
        return 0.2126*linear(c.r)+0.7152*linear(c.g)+0.0722*linear(c.b)+0.05
    }
    function readable(c: color, surface: color): color {
        const bg = luminance(surface)
        for (let i=0; i<10; ++i) {
            const ratio = luminance(c)/bg
            if (ratio>=4.5 || ratio<=1/4.5) return c
            c = Qt.tint(c, Qt.rgba(fg.r,fg.g,fg.b,0.18))
        }
        return fg
    }
    function mix(c: color, amount: real): color {
        return Qt.tint(paper, Qt.rgba(c.r,c.g,c.b,amount))
    }
    readonly property var categories: [qsTr("Length"),qsTr("Speed"),qsTr("Temperature"),qsTr("Mass"),
        qsTr("Volume"),qsTr("Area"),qsTr("Time"),qsTr("Data"),qsTr("Energy"),qsTr("Pressure"),qsTr("Angle"),qsTr("Power")]
    property bool inverse: false
    readonly property var pad: mode === 0 ?
        ["%","CE","C","⌫","1/x","x²","√","÷","7","8","9","×","4","5","6","−","1","2","3","+","±","0",".","="] :
        mode === 1 ?
        ["2nd", inverse?"asin":"sin",inverse?"acos":"cos",inverse?"atan":"tan",backend.degrees?"DEG":"RAD",
         "π","e","n!","C","⌫",
         "x²","1/x","|x|","mod","%",
         "√","(",")","CE","÷",
         "^","7","8","9","×",
         "10ˣ","4","5","6","−",
         "log","1","2","3","+",
         inverse?"eˣ":"ln","±","0",".","="] :
        ["7","8","9","⌫","4","5","6","C","1","2","3","±","0",".","swap","copy"]

    function act(k: string) {
        if (k === "2nd") inverse = !inverse
        else if (k === "copy") {
            backend.copy()
            copied.restart()
        } else backend.press(k)
    }
    Timer { id: copied; interval: 900 }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+W"; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+1"; onActivated: backend.select(0,0) }
    Shortcut { sequence: "Ctrl+2"; onActivated: backend.select(0,1) }
    Shortcut { sequence: "Ctrl+3"; onActivated: backend.select(0,2) }
    Shortcut { sequence: "Ctrl+C"; onActivated: act("copy") }
    Shortcut { sequence: "Ctrl+V"; onActivated: backend.paste() }
    Shortcut { sequence: "Ctrl+H"; enabled: !converting; onActivated: showList(4) }
    Shortcut { sequence: "Ctrl+F"; enabled: converting; onActivated: showList(2) }
    Shortcut { sequence: "Ctrl+T"; enabled: converting; onActivated: showList(3) }
    Shortcut { sequence: "Ctrl+U"; enabled: converting; onActivated: showList(1) }
    Shortcut { sequence: "?"; onActivated: showList(0) }
    Shortcut { sequence: "F1"; onActivated: showList(0) }
    Shortcut { sequence: "Escape"; enabled: !help.visible; onActivated: act("C") }
    Instantiator {
        model: ["0","1","2","3","4","5","6","7","8","9",".",",","+","-","*","/","%","^","(",")","=","Return","Enter","Space","Backspace","Delete","F9"]
        delegate: Shortcut {
            required property string modelData
            sequence: modelData
            enabled: !help.visible
            onActivated: {
                const k = ({"-":"−","*":"×","/":"÷",",":".","Return":"=","Enter":"=","Space":"=",
                            "Backspace":"⌫","Delete":"CE","F9":"±"})[modelData] || modelData
                if (converting && k==="−") act("±")
                else if (mode === 1 || !"^()".includes(k)) act(k)
            }
        }
    }

    component Key: AbstractButton {
        id: button
        property color fill: "transparent"
        property color tone: fg
        property int size: base
        property bool strong: false
        hoverEnabled: true
        opacity: enabled ? 1 : 0.42
        scale: down ? 0.96 : 1
        Behavior on scale { NumberAnimation { duration: 75 } }
        background: Rectangle {
            radius: Math.min(theme.radius,height/2)
            color: button.fill
            border.width: button.visualFocus ? 1 : 0
            border.color: button.tone
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: button.tone
                opacity: button.down ? 0.19 : button.hovered ? 0.09 : 0
                Behavior on opacity { NumberAnimation { duration: 95 } }
            }
        }
        contentItem: Text {
            text: button.text
            color: button.tone
            font.pixelSize: button.size
            font.weight: button.strong ? Font.DemiBold : Font.Medium
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            fontSizeMode: Text.Fit
            minimumPixelSize: 9
            elide: Text.ElideLeft
        }
    }
    component Readout: Text {
        color: fg
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: base * 4
        font.weight: Font.Medium
        fontSizeMode: Text.Fit
        minimumPixelSize: 12
        elide: Text.ElideLeft
        textFormat: Text.PlainText
        TapHandler { enabled: !converting; onTapped: act("copy") }
    }
    Item {
        id: frame
        anchors.centerIn: parent
        width: Math.min(parent.width-32, Math.max(480,parent.height*0.94))
        height: Math.min(parent.height-28,850)
        LayoutMirroring.enabled: win.rtl
        LayoutMirroring.childrenInherit: true
        Item {
            id: tabs
            anchors.left: parent.left
            width: parent.width-46
            height: 42
            Row {
                anchors.fill: parent
                Repeater {
                    model: [qsTr("Standard"),qsTr("Scientific"),qsTr("Convert")]
                    Key {
                        required property int index
                        required property string modelData
                        width: tabs.width/3
                        height: tabs.height
                        text: modelData
                        tone: mode === index ? ink : muted
                        strong: mode === index
                        onClicked: backend.select(0,index)
                    }
                }
            }
            Rectangle {
                width: tabs.width/3 - 12
                height: 2
                color: accent
                y: tabs.height-2
                x: 6 + (win.rtl ? 2-mode : mode)*tabs.width/3
                Behavior on x { NumberAnimation { duration: 170; easing.type: Easing.OutCubic } }
            }
        }
        Key {
            anchors.right: parent.right
            width: 40
            height: tabs.height
            text: converting ? "?" : ""
            Canvas {
                visible: !converting
                width: 22
                height: 22
                anchors.centerIn: parent
                property color stroke: muted
                onStrokeChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    ctx.strokeStyle = stroke
                    ctx.lineWidth = 1.8
                    ctx.lineCap = "round"
                    ctx.lineJoin = "round"
                    ctx.beginPath()
                    ctx.arc(11,11,8.5,Math.PI*0.92,Math.PI*2.05,false)
                    ctx.arc(11,11,8.5,Math.PI*0.05,Math.PI*0.78,false)
                    ctx.moveTo(2.4,5)
                    ctx.lineTo(2.4,9.2)
                    ctx.lineTo(6.6,9.2)
                    ctx.moveTo(11,6)
                    ctx.lineTo(11,11)
                    ctx.lineTo(14.5,13)
                    ctx.stroke()
                }
            }
            Accessible.name: converting ? qsTr("Shortcuts") : qsTr("History")
            size: converting ? base+4 : base+11
            tone: muted
            onClicked: showList(converting?0:4)
            ToolTip.visible: hovered
            ToolTip.delay: 500
            ToolTip.text: Accessible.name
        }
        Rectangle { width: parent.width; y: tabs.height; height: 1; color: mix(fg,0.13) }
        Item {
            id: body
            anchors.top: tabs.bottom
            anchors.topMargin: 10
            anchors.bottom: parent.bottom
            width: parent.width
            NumberAnimation { id: fade; target: body; property: "opacity"; from: 0.46; to: 1; duration: 150; easing.type: Easing.OutQuad }
            Connections { target: win; function onModeChanged() { fade.restart() } }
            Item {
                visible: !converting
                width: parent.width-20
                anchors.horizontalCenter: parent.horizontalCenter
                height: grid.y-44
                Readout {
                    width: parent.width
                    height: parent.height*0.3
                    text: copied.running ? qsTr("Copied") : backend.expression
                    color: muted
                    font.pixelSize: base+3
                    anchors.bottom: number.top
                }
                Readout {
                    id: number
                    width: parent.width
                    height: parent.height*0.64
                    anchors.bottom: parent.bottom
                    text: backend.display
                }
            }
            Row {
                visible: !converting
                anchors.bottom: grid.top
                anchors.bottomMargin: 6
                width: parent.width
                height: 34
                Repeater {
                    model: ["MC","MR","M+","M−","MS"]
                    Key {
                        required property string modelData
                        width: body.width/5
                        height: 34
                        size: base-1
                        text: modelData
                        enabled: backend.stored || (text!=="MC" && text!=="MR")
                        tone: text==="MR" ? ink : muted
                        onClicked: act(text)
                    }
                }
            }
            Column {
                visible: converting
                width: parent.width
                height: grid.y-12
                spacing: 6
                Key {
                    width: parent.width
                    height: Math.min(44,parent.height*0.24)
                    text: categories[backend.category]+"  ▾"
                    tone: ink
                    strong: true
                    fill: mix(accent,0.1)
                    onClicked: showList(1)
                }
                Repeater {
                    model: 2
                    Item {
                        required property int index
                        width: body.width
                        height: (grid.y-24-Math.min(44,(grid.y-12)*0.24))/2
                        Key {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width*0.28
                            height: Math.min(parent.height,46)
                            text: backend.units[index ? backend.to : backend.from]+"  ▾"
                            fill: mix(fg,0.07)
                            onClicked: showList(2+index)
                        }
                        Readout {
                            width: parent.width*0.68
                            height: parent.height
                            anchors.right: parent.right
                            text: index ? backend.output : backend.display
                            color: index ? ink : fg
                            font.pixelSize: base*3
                        }
                    }
                }
            }
            Grid {
                id: grid
                anchors.bottom: parent.bottom
                width: parent.width
                height: parent.height * (mode===0 ? 0.69 : converting ? 0.55 : 0.74)
                columns: mode===1 ? 5 : 4
                spacing: mode===1 ? 5 : 6
                LayoutMirroring.enabled: false
                Repeater {
                    model: pad
                    Key {
                        required property string modelData
                        readonly property bool numeric: "0123456789.±".includes(modelData)
                        readonly property bool primary: modelData==="=" || modelData==="copy" || (modelData==="2nd" && inverse)
                        readonly property bool op: "+−×÷".includes(modelData) || modelData==="swap"
                        objectName: "key"+modelData
                        width: (grid.width-(grid.columns-1)*grid.spacing)/grid.columns
                        height: (grid.height+grid.spacing)/(pad.length/grid.columns)-grid.spacing
                        text: modelData==="copy" ? (copied.running ? "✓" : qsTr("Copy")) :
                              modelData==="swap" ? "⇅" : modelData==="^" ? "xʸ" : modelData
                        Accessible.name: modelData==="swap" ? qsTr("Swap units") : text
                        fill: primary ? accent : op ? mix(accent,0.17) : mix(fg,numeric?0.115:0.055)
                        tone: primary ? theme.accentForeground : op || modelData==="DEG" || modelData==="RAD" ? ink :
                              modelData==="C" ? clearInk : fg
                        size: modelData==="copy" ? base : base+(op || text==="="?12:numeric?8:mode===1?1:4)
                        strong: primary || modelData==="C"
                        onClicked: act(modelData)
                    }
                }
            }
        }
    }
    property int field: 0
    function showList(n: int) {
        if (help.visible && field===n) { help.close(); return }
        field=n
        list.positionViewAtBeginning()
        help.open()
    }
    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: parent
        width: frame.width
        height: Math.min(frame.height,112+list.count*44)
        modal: true
        focus: true
        padding: 14
        background: Rectangle { color: paper; radius: theme.radius; border.color: mix(fg,0.24) }
        contentItem: ColumnLayout {
            LayoutMirroring.enabled: win.rtl
            LayoutMirroring.childrenInherit: true
            RowLayout {
                Text {
                    Layout.fillWidth: true
                    color: ink
                    font.pixelSize: base+2
                    font.bold: true
                    text: [qsTr("Shortcuts"),qsTr("Convert"),qsTr("From"),qsTr("To"),qsTr("History")][field]
                }
                Key {
                    visible: field===4 && backend.history.length>0
                    implicitWidth: 80
                    implicitHeight: 36
                    text: qsTr("Clear")
                    onClicked: act("clearHistory")
                }
                Key { implicitWidth: 36; implicitHeight: 36; size: 22; text: "×"; onClicked: help.close() }
            }
            Text {
                visible: field===4 && !backend.history.length
                color: muted
                text: qsTr("No calculations yet")
            }
            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                ScrollBar.vertical: ScrollBar {}
                model: field===0 ? [qsTr("Modes  ·  Ctrl + 1 / 2 / 3"),qsTr("History  ·  Ctrl + H"),qsTr("Units  ·  Ctrl + U"),
                    qsTr("Copy / Paste  ·  Ctrl + C / V"),qsTr("Clear  ·  Esc"),qsTr("Change sign  ·  F9"),
                    qsTr("Equals  ·  Enter"),qsTr("Shortcuts  ·  F1"),qsTr("Quit  ·  Ctrl + Q")] :
                    field===1 ? categories : field===4 ? backend.history : backend.units
                delegate: Key {
                    required property string modelData
                    required property int index
                    width: list.width
                    height: 44
                    text: modelData
                    fill: field>0 && field<4 && index===[-1,backend.category,backend.from,backend.to][field] ? mix(accent,0.16) : "transparent"
                    onClicked: {
                        if (field===4) backend.recall(index)
                        else if (field) backend.select(field,index)
                        help.close()
                    }
                }
            }
        }
    }
}
