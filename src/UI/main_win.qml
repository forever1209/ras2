import QtQuick 2.15
import QtQuick.Controls 2.15
import QtMultimedia 6.5
import QtWebEngine
import QtWebChannel

ApplicationWindow {
    id: appWindow
    width: 1600
    height: 1600 / (32 / 9)
    visible: true
    color: "black"

    // 行车模式：0=前进，1=倒车
    property int driveMode: 0

    property double video_height: height
    property double back_width_lef_rig: width * 1388/(1388 + 2344 + 1388) * (2/5)
    property double front_video_width: width * 2344/(1388 + 2344 + 1388)
    property double front_left_video_width: width * 1388/(1388 + 2344 + 1388)
    property double front_right_video_width: width * 1388/(1388 + 2344 + 1388)

    property double back_video_width: width * 2344/(1388 + 2344 + 1388) * (2/5)
    property double back_video_height: video_height * (1/3)
    
    property double back_left_width: back_width_lef_rig
    property double back_left_height: video_height * (2/5)
    property double back_right_width: back_width_lef_rig
    property double back_right_height: video_height * (2/5)

    property double surround_width:  width * (75/1600)
    property double surround_height:  height * (105/450)

    component TrroVideo: Rectangle {
        property bool mirrorHorizontal: false   // 水平镜像
        property bool mirrorVertical: false     // 垂直镜像
        VideoOutput {
            id: video
            anchors.fill: parent
            fillMode: VideoOutput.Stretch
            // 应用镜像
            transform: Scale {
                xScale: mirrorHorizontal ? -1 : 1
                yScale: mirrorVertical ? -1 : 1
                origin.x: video.width / 2
                origin.y: video.height / 2
            }
        }
        readonly property alias videoSink: video.videoSink
    }

    Rectangle {
        anchors.fill: parent
        color: "#17181b"

        // 前视
        TrroVideo {
            id: front_video
            x: driveMode === 0 ? front_left_video_width : 0
            y: 0
            height: driveMode === 0 ? video_height : parent.height
            width: driveMode === 0 ? front_video_width : parent.width
            visible: true
        }

        // 前左
        TrroVideo {
            id: front_left_video
            x: 0 
            y: 0
            height: video_height
            width: front_left_video_width
            visible: driveMode === 0   // 倒车时隐藏
        }

        // 前右
        TrroVideo {
            id: front_right_video
            x: parent.width  - front_right_video_width
            y: 0
            height: video_height
            width: front_right_video_width
            visible: driveMode === 0   // 倒车时隐藏
        }

        // 后左
        TrroVideo {
            id: back_left_video
            x: 0
            y: 0
            height: back_left_height
            width: back_left_width
            visible: true
            mirrorHorizontal: true
        }

        // 后右
        TrroVideo {
            id: back_right_video
            x: parent.width - back_right_width
            y: 0
            height: back_right_height
            width: back_right_width
            visible: true
            mirrorHorizontal: true
        }

        // 后视
        TrroVideo {
            id: back_video
            x: driveMode === 0 ? parent.width/2 - (back_video_width /2) : parent.width/2 - ((parent.width * 2/3) /2)
            y: 0
            height: driveMode === 0 ? back_video_height : (parent.height * 3/5)
            width: driveMode === 0 ? back_video_width : (parent.width * 2/3)
            visible: true
            mirrorHorizontal: true
        }

        // 环视
        TrroVideo {
            id: surround_video
            x: parent.width * (1013 / 1600)
            y: parent.height - surround_height - 20
            height: surround_height
            width: surround_width
            visible: true
        }

        WebEngineView {
            id: webview
            anchors.fill: parent
            backgroundColor: "transparent"
            url: ""
            webChannel: WebChannel {
                Component.onCompleted: {
                    registerObject("bridge", ras_bridge)
                }
            }
            Component.onCompleted: {
               webview.url = ras_bridge.GetWebUrl()
               console.log('WEB LOAD URL ', webview.url)
            }
            //onJavaScriptConsoleMessage: function(level, message, lineNumber, sourceID) {
            //    console.log("[WEB]", message, " (line:", lineNumber, "source:", sourceID, ")");
            //}
        }
    }


    function checkOutDriveMode (cppDriveMode) {  //槽函数
        console.log("cppDriveMode: " + cppDriveMode)
        driveMode = cppDriveMode
    }


    Component.onCompleted: {
        frontProvider.setVideoSink(front_video.videoSink)
        frontleftProvider.setVideoSink(front_left_video.videoSink)
        frontrightProvider.setVideoSink(front_right_video.videoSink)
        backProvider.setVideoSink(back_video.videoSink)
        backleftProvider.setVideoSink(back_left_video.videoSink)
        backrightProvider.setVideoSink(back_right_video.videoSink)
        surroundProvider.setVideoSink(surround_video.videoSink)

        ras_bridge.signalCheckDriveMode.connect(checkOutDriveMode)

        ras_bridge.webview_log(0 , "qml初始化完成")
    }

    
}
