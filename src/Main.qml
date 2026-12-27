import QtQuick
import QtQuick.Shapes
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 416
    height: 614
    minimumWidth: 320
    minimumHeight: 365
    visible: true
    title: "Sumly"
    color: theme.background
    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rtl: Qt.locale(translator.language).textDirection === Qt.RightToLeft
    readonly property int mode: backend.mode
    onModeChanged: { copied.stop(); if (help.visible) help.close() }
    readonly property bool converting: mode === 2
    readonly property int base: Math.round(theme.textSize * Math.max(1, Math.min(1.6, Math.min(width, height) / 660)))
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
        ["7","8","9","⌫","4","5","6","C","1","2","3","±","0",".","00","copy"]

    function act(k: string) {
        if (k === "swap") spin.restart()
        if (k === "=" && !converting) settle.restart()
        if (k !== "copy") copied.stop()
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
    readonly property bool wide: width >= 640 && width >= height * 1.12
    readonly property int margin: Math.round(Math.min(42, Math.max(12, Math.min(width,height)*0.037)))
    readonly property var modes: [qsTr("Standard"),qsTr("Scientific"),qsTr("Convert")]
    readonly property var glyphs: [
        "M4 7h6M7 4v6M14 7h6M5 15l4 4M9 15l-4 4M14 15h6M14 19h6",
        "M19 4H6l7 8-7 8h13",
        "M3 8h17l-4-4M21 16H4l4 4"]
    readonly property string clockIcon: "M3 5v5h5M3 10a9 9 0 1 1 1 7M12 7v5l4 2"
    readonly property string copyIcon: "M9 9h11v12H9zM15 5V3H4v12h1"
    readonly property string checkIcon: "M4 12l5 5L20 6"
    Shortcut { sequence: "Ctrl+M"; onActivated: showList(5) }
    Shortcut { sequence: "Ctrl+I"; enabled: converting && !help.visible; onActivated: backend.editSide(!backend.reverse) }
    Shortcut { sequence: "Ctrl+R"; enabled: converting && !help.visible; onActivated: act("swap") }
    component Glyph: Item {
        id: icon
        implicitWidth: base+6
        implicitHeight: implicitWidth
        property string path
        property color stroke: ink
        width: base + 6
        height: width
        Shape {
            width: 24
            height: 24
            scale: icon.width/24
            transformOrigin: Item.TopLeft
            ShapePath {
                strokeColor: icon.stroke
                strokeWidth: 1.85
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: icon.path }
            }
        }
    }
    component Picker: Key {
        id: pick
        property int menu
        property string mark
        property bool alignedRight: false
        height: Math.max(34,base*2.6)
        onClicked: showList(menu)
        contentItem: Item {
            Row {
                anchors.verticalCenter: parent.verticalCenter
                x: (pick.alignedRight !== win.rtl) ? parent.width-width : 0
                spacing: 6
                Glyph {
                    visible: pick.mark !== ""
                    path: pick.mark
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: pick.text
                    color: pick.tone
                    width: Math.min(implicitWidth,Math.max(1,pick.width-(pick.mark ? base+18 : 6)-arrow.width))
                    font.pixelSize: pick.size
                    font.weight: Font.DemiBold
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 10
                    elide: Text.ElideRight
                    anchors.verticalCenter: parent.verticalCenter
                }
                Glyph {
                    id: arrow
                    path: "M6 9l6 6 6-6"
                    stroke: pick.hovered ? ink : muted
                    width: base+2
                    anchors.verticalCenter: parent.verticalCenter
                    rotation: help.opened && field===pick.menu ? 180 : 0
                    Behavior on rotation { NumberAnimation { duration: 140 } }
                }
            }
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
    }
    component Tool: Key {
        id: tool
        property string mark
        width: Math.max(36,base*2.6)
        height: width
        contentItem: Item {
            Glyph { anchors.centerIn: parent; path: tool.mark; stroke: tool.hovered ? ink : tool.tone }
        }
        Accessible.name: text
        ToolTip.visible: hovered
        ToolTip.delay: 500
        ToolTip.text: text
    }
    component Rule: Rectangle {
        height: 1
        width: parent.width
        color: mix(fg,0.135)
    }
    Item {
        id: frame
        anchors.fill: parent
        anchors.margins: margin
        LayoutMirroring.enabled: win.rtl
        LayoutMirroring.childrenInherit: true
        Item {
            id: panel
            anchors.left: parent.left
            width: wide ? Math.round(parent.width*0.425)-margin : parent.width
            height: wide ? parent.height : grid.y - 6
            Item {
                id: header
                width: parent.width
                height: Math.max(36,base*2.6)
                Picker {
                    objectName: "modePicker"
                    anchors.left: parent.left
                    width: Math.min(220, parent.width*(converting ? 0.51 : 0.65))
                    text: modes[mode]
                    size: base+2
                    mark: glyphs[mode]
                    menu: 5
                }
                Picker {
                    visible: converting
                    width: parent.width*0.47
                    anchors.right: parent.right
                    alignedRight: true
                    text: categories[backend.category]
                    menu: 1
                    tone: ink
                }
                Row {
                    visible: !converting
                    anchors.right: parent.right
                    spacing: 6
                    Tool {
                        text: copied.running ? qsTr("Copied") : qsTr("Copy")
                        mark: copied.running ? checkIcon : copyIcon
                        tone: copied.running ? ink : muted
                        onClicked: act("copy")
                    }
                    Tool {
                        text: qsTr("History")
                        mark: clockIcon
                        tone: muted
                        onClicked: showList(4)
                    }
                }
            }
            Item {
                id: content
                anchors.top: header.bottom
                anchors.bottom: parent.bottom
                width: parent.width
                NumberAnimation { id: reveal; target: content; property: "opacity"; from: 0.32; to: 1; duration: 155; easing.type: Easing.OutCubic }
                Connections { target: win; function onModeChanged() { reveal.restart() } }
                Item {
                    id: screen
                    visible: !converting
                    width: parent.width
                    height: wide ? parent.height*0.54 : memory.y
                    Item {
                        width: parent.width
                        height: Math.min(parent.height,base*(wide?10:7.5))
                        anchors.verticalCenter: parent.verticalCenter
                        Readout {
                            width: parent.width
                            height: parent.height*0.28
                            text: backend.expression
                            color: muted
                            font.pixelSize: base*(wide?1.45:1.14)
                        }
                        Readout {
                            width: parent.width
                            height: parent.height*0.72
                            anchors.bottom: parent.bottom
                            text: backend.display
                            transform: Translate { id: lift }
                            NumberAnimation { id: settle; target: lift; property: "y"; from: 5; to: 0; duration: 145; easing.type: Easing.OutCubic }
                            font.pixelSize: base*(wide?6.6:4.5)
                            TapHandler { onTapped: act("copy") }
                        }
                    }
                }
                Row {
                    id: memory
                    visible: !converting
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: Math.min(content.height*0.34,base*(wide?3.5:2.45))
                    Repeater {
                        model: ["MC","MR","M+","M−","MS"]
                        Key {
                            required property string modelData
                            width: memory.width/5
                            height: memory.height
                            size: base
                            text: modelData
                            enabled: backend.stored || (text!=="MC" && text!=="MR")
                            tone: text==="MR" ? ink : muted
                            onClicked: act(text)
                        }
                    }
                }
                Item {
                    id: recent
                    visible: !converting && wide && backend.history.length>0
                    width: parent.width
                    anchors.top: screen.bottom
                    anchors.bottom: memory.top
                    Rule {}
                    Text {
                        color: muted
                        font.pixelSize: base
                        font.weight: Font.Medium
                        text: qsTr("History")
                        height: base*2.7
                        verticalAlignment: Text.AlignVCenter
                    }
                    Key {
                        anchors.right: parent.right
                        width: base*4
                        height: base*2.7
                        text: qsTr("Clear")
                        tone: ink
                        onClicked: act("clearHistory")
                    }
                    ListView {
                        width: parent.width
                        y: base*2.7
                        height: parent.height-y-2
                        clip: true
                        model: visible ? backend.history : []
                        ScrollBar.vertical: ScrollBar {}
                        delegate: Key {
                            required property string modelData
                            required property int index
                            width: ListView.view.width
                            height: base*2.8
                            text: modelData
                            onClicked: backend.recall(index)
                            contentItem: Item {
                                Readout {
                                    width: parent.width*0.55
                                    height: parent.height
                                    horizontalAlignment: Text.AlignLeft
                                    color: muted
                                    text: modelData.slice(0,modelData.lastIndexOf(" = "))
                                    font.pixelSize: base*1.1
                                }
                                Readout {
                                    width: parent.width*0.42
                                    height: parent.height
                                    anchors.right: parent.right
                                    text: modelData.slice(modelData.lastIndexOf(" = ")+3)
                                    font.pixelSize: base*1.3
                                }
                            }
                        }
                    }
                    Rule { anchors.bottom: parent.bottom }
                }
                Item {
                    id: conversion
                    visible: converting
                    anchors.fill: parent
                    readonly property bool stacked: height>260
                    Repeater {
                        model: 2
                        Item {
                            required property int index
                            readonly property bool active: backend.reverse === (index===1)
                            readonly property int unit: index ? backend.to : backend.from
                            width: conversion.width
                            height: conversion.height/2
                            y: index*height
                            Item {
                                anchors.verticalCenter: parent.verticalCenter
                                width: parent.width
                                height: conversion.stacked ? Math.min(parent.height-24,base*8.2) : parent.height
                                Picker {
                                    objectName: "unit"+index
                                    alignedRight: conversion.stacked
                                    width: conversion.stacked ? parent.width : parent.width*0.44
                                    height: conversion.stacked ? parent.height*0.32 : parent.height*0.8
                                    y: conversion.stacked ? 0 : parent.height*0.1
                                    text: backend.names[unit] || ""
                                    size: base+1
                                    menu: 2+index
                                    tone: muted
                                }
                                Readout {
                                    id: amount
                                    objectName: "value"+index
                                    width: (conversion.stacked ? parent.width : parent.width*0.54)-8
                                    anchors.rightMargin: 8
                                    height: conversion.stacked ? parent.height*0.68 : parent.height*0.86
                                    anchors.right: parent.right
                                    anchors.verticalCenter: conversion.stacked ? undefined : parent.verticalCenter
                                    anchors.bottom: conversion.stacked ? parent.bottom : undefined
                                    font.pixelSize: base*(conversion.stacked?4.8:2.7)
                                    text: active ? backend.display : backend.output
                                    color: active ? fg : ink
                                    Behavior on color { ColorAnimation { duration: 130 } }
                                    TapHandler { onTapped: backend.editSide(index===1) }
                                    HoverHandler { cursorShape: Qt.IBeamCursor }
                                    Rectangle {
                                        width: 2
                                        height: Math.min(amount.height*0.66,amount.contentHeight*0.8)
                                        anchors.left: parent.right
                                        anchors.leftMargin: 5
                                        anchors.verticalCenter: parent.verticalCenter
                                        color: ink
                                        opacity: active ? 0.8 : 0
                                        Behavior on opacity { NumberAnimation { duration: 135 } }
                                    }
                                }
                            }
                        }
                    }
                    Rule { anchors.verticalCenter: parent.verticalCenter }
                    Tool {
                        id: swap
                        objectName: "swap"
                        anchors.centerIn: parent
                        text: qsTr("Swap units")
                        mark: "M7 20V4L3 8M17 4v16l4-4"
                        fill: mix(accent,0.14)
                        tone: ink
                        width: Math.min(conversion.height*0.28,base*2.9)
                        onClicked: act("swap")
                        RotationAnimation { id: spin; target: swap; property: "rotation"; from: 0; to: 180; duration: 185; easing.type: Easing.OutCubic }
                    }
                }
            }
        }
        Grid {
            id: grid
            anchors.bottom: parent.bottom
            objectName: "pad"
            x: wide && !win.rtl ? parent.width-width : 0
            width: wide ? parent.width-panel.width-2*margin : parent.width
            height: wide ? parent.height : parent.height * (converting ? 0.54 : mode===1 ? 0.69 : 0.65)
            columns: mode===1 ? 5 : 4
            spacing: Math.max(4,Math.round(Math.min(width,height)*(mode===1 ? 0.012 : 0.016)))
            LayoutMirroring.enabled: false
            NumberAnimation { id: appear; target: grid; property: "opacity"; from: 0.52; to: 1; duration: 140; easing.type: Easing.OutQuad }
            Connections { target: win; function onModeChanged() { appear.restart() } }
            Repeater {
                model: pad
                Key {
                    required property string modelData
                    readonly property bool numeric: "0123456789.±".includes(modelData) || modelData==="00"
                    readonly property bool primary: modelData==="=" || modelData==="copy" || (modelData==="2nd" && inverse)
                    readonly property bool op: "+−×÷".includes(modelData)
                    objectName: "key"+modelData
                    width: (grid.width-(grid.columns-1)*grid.spacing)/grid.columns
                    height: (grid.height+grid.spacing)/(pad.length/grid.columns)-grid.spacing
                    text: modelData==="copy" ? (copied.running ? "✓" : qsTr("Copy")) :
                          modelData==="^" ? "xʸ" : modelData
                    Accessible.name: text
                    fill: primary ? accent : op ? mix(accent,0.17) : mix(fg,numeric?0.115:0.055)
                    tone: primary ? theme.accentForeground : op || modelData==="DEG" || modelData==="RAD" ? ink :
                          modelData==="C" ? clearInk : fg
                    size: Math.round(base * (modelData==="copy" ? 1.12 :
                          op || text==="=" ? 2.05 : numeric ? 1.72 : mode===1 ? 1.1 : 1.3))
                    strong: primary || modelData==="C"
                    onClicked: act(modelData)
                }
            }
        }
    }
    property int field: 0
    function showList(n: int) {
        if (help.visible && field===n) { help.close(); return }
        field=n
        help.open()
        list.currentIndex = Math.max(0,help.selection)
        list.positionViewAtIndex(list.currentIndex,ListView.Contain)
        list.forceActiveFocus()
    }
    function choose(index: int) {
        if (index<0) return
        copied.stop()
        if (field===4) backend.recall(index)
        else if (field) backend.select(field===5 ? 0 : field,index)
        help.close()
    }
    Popup {
        id: help
        objectName: "help"
        readonly property int selection: [-1,backend.category,backend.from,backend.to,-1,mode][field]
        readonly property bool menu: field===5 || field===1
        width: Math.min(frame.width,menu ? Math.max(248,base*16) : base*29)
        height: Math.min(frame.height-(menu?header.height:0),(menu?16:62)+Math.max(1,list.count)*rowHeight)
        readonly property int rowHeight: Math.max(40,base*2.8)
        x: menu ? margin+panel.x+((field===1)!==win.rtl ? panel.width-width : 0) : (win.width-width)/2
        y: menu ? margin+header.height : (win.height-height)/2
        modal: true
        focus: true
        padding: 8
        dim: !menu
        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 115 }
            NumberAnimation { property: "scale"; from: 0.98; to: 1; easing.type: Easing.OutCubic; duration: 140 }
        }
        exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: 85 } }
        background: Rectangle { color: mix(fg,0.045); radius: theme.radius; border.color: mix(fg,0.21) }
        contentItem: ColumnLayout {
            LayoutMirroring.enabled: win.rtl
            LayoutMirroring.childrenInherit: true
            RowLayout {
                visible: !help.menu
                Text {
                    Layout.leftMargin: 10
                    Layout.fillWidth: true
                    color: ink
                    font.pixelSize: base+1
                    font.bold: true
                    text: [qsTr("Shortcuts"),qsTr("Convert"),qsTr("From"),qsTr("To"),qsTr("History"),""][field]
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
                Layout.leftMargin: 10
                text: qsTr("No calculations yet")
            }
            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                keyNavigationWraps: true
                Keys.onReturnPressed: choose(currentIndex)
                Keys.onEnterPressed: choose(currentIndex)
                ScrollBar.vertical: ScrollBar {}
                model: field===0 ? [qsTr("Modes  ·  Ctrl + 1 / 2 / 3"),qsTr("Swap units  ·  Ctrl + R"),qsTr("Edit other value  ·  Ctrl + I"),qsTr("History  ·  Ctrl + H"),qsTr("Units  ·  Ctrl + U"),
                    qsTr("Copy / Paste  ·  Ctrl + C / V"),qsTr("Clear  ·  Esc"),qsTr("Change sign  ·  F9"),
                    qsTr("Equals  ·  Enter"),qsTr("Shortcuts  ·  F1"),qsTr("Quit  ·  Ctrl + Q")] :
                    field===1 ? categories : field===4 ? backend.history : field===5 ? modes : backend.names
                delegate: Key {
                    id: option
                    required property string modelData
                    required property int index
                    readonly property bool selected: index===help.selection
                    width: list.width
                    height: help.rowHeight
                    text: modelData
                    fill: ListView.isCurrentItem ? mix(accent,0.16) : "transparent"
                    onClicked: choose(index)
                    contentItem: RowLayout {
                        Item { implicitWidth: 5 }
                        Glyph { visible: field===5; path: glyphs[option.index] || "" }
                        Text {
                            text: option.modelData
                            color: option.selected ? ink : fg
                            font.pixelSize: base
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 10
                            elide: Text.ElideLeft
                            Layout.fillWidth: true
                        }
                        Text {
                            color: muted
                            font.pixelSize: base-1
                            text: field===5 ? "Ctrl+"+(option.index+1) :
                                  field===2 || field===3 ? backend.units[option.index] || "" : ""
                        }
                        Glyph { visible: option.selected; path: checkIcon; Layout.preferredWidth: base+2 }
                        Item { implicitWidth: 5 }
                    }
                }
            }
        }
    }
}
