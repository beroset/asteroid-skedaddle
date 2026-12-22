/*
 * Copyright (C) 2025-2026 Ed Beroset <beroset@ieee.org>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

import QtQuick
import QtQuick.Layouts
import Nemo.Mce
import org.asteroid.controls

Item {
    function extractUnits(milliseconds) {
        const totalSeconds = Math.floor(milliseconds / 1000);
        const tenths = Math.floor((milliseconds % 1000) / 100);
        const hours = Math.floor(totalSeconds / 3600);
        const minutes = Math.floor((totalSeconds % 3600) / 60);
        const seconds = totalSeconds % 60;
        return [hours, minutes, seconds, tenths];
    }
    function formatMilliseconds(milliseconds) {
        const [hours, minutes, seconds, tenths] = extractUnits(milliseconds);
        const parts = [];
        if (hours > 0) {
            parts.push(hours.toString());
            parts.push(minutes.toString().padStart(2, '0'));
            parts.push(seconds.toString().padStart(2, '0') + "." + tenths);
        } else if (minutes > 0) {
            parts.push(minutes.toString())
            parts.push(seconds.toString().padStart(2, '0') + "." + tenths);
        } else {
            parts.push(seconds.toString() + "." + tenths);
        }
        return parts.join(':');
    }
    function formatDistance(kilometers) {
        var dist = kilometers * (useMiles.value ? app.kmToMiles : 1)
        var distanceUnits = useMiles.value ? 
            //: Abbreviation for miles
            //% "mi"
            qsTrId("id-mile-abbrev") : 
            //: Abbreviation for kilometers
            //% "km"
            qsTrId("id-km-abbrev")
        return `${dist.toFixed(2)} ${distanceUnits}`
    }
    MceBatteryLevel {
        id: batteryLevel
    }
    Timer {
        id: whiteflag
        interval: 2000
        repeat: false
        running: false
        onTriggered: waypoint.iconColor = "white"
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 10
        Label {
            id: distance
            Layout.topMargin: parent.height * 0.15
            Layout.alignment: Qt.AlignCenter
            Layout.preferredHeight: parent.height * 0.17
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font {
                pixelSize: parent.height * 0.15
            }
            text: formatDistance(recorder.distance)
        }
        RowLayout {
            width: parent.width
            IconButton {
                id: startstop
                enabled: recorder.connected
                iconName: recorder.recording ? "ios-pause" : "ios-play"
                onClicked: recorder.recording ? recorder.stop() : recorder.start()
            }
            GridLayout {
                columns: 3
                Label {
                    //: label for number of satellites available and visible
                    //: Note that this must be a short string
                    //% "sats"
                    text: qsTrId("id-sats")
                    Layout.fillWidth: true
                }
                Label {
                    //: label for heartrate beats per minute
                    //: Note that this must be a short string
                    //% "bpm"
                    text: qsTrId("id-heartrate")
                    Layout.fillWidth: true
                }
                Label {
                    text: batteryLevel.percent + "%"
                }
                Label {
                    id: satvis
                    text: recorder.satellitesUsed + "/" + recorder.satellitesVisible
                    color: recorder.satellitesUsed == 0 ? "lightpink" : recorder.satellitesUsed > 3 ? "lightgreen" : "lightyellow"
                    Layout.fillWidth: true
                }
                Label {
                    text: recorder.heartrate
                    Layout.fillWidth: true
                }
                Label {
                    text: now.toLocaleTimeString("HH:mm:ss")
                }
            }

            IconButton {
                iconName: "ios-settings"
                Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
                onClicked: layerStack.push(configLayer,{})
            }
        }
        Label {
            id: time
            Layout.alignment: Qt.AlignCenter
            Layout.preferredHeight: parent.height * 0.17
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font {
                pixelSize: parent.height * 0.15
            }
            text: formatMilliseconds(recorder.elapsed);
        }
        IconButton {
            id: waypoint
            iconName: "ios-flag"
            Layout.alignment: Qt.AlignCenter
            Layout.topMargin: parent.height * 0.03
            Layout.preferredHeight: parent.height * 0.15
            onClicked: recorder.waypoint()
            Connections {
                target: recorder
                function onWaypointLogged() {
                    waypoint.iconColor = "lightgreen"
                    whiteflag.start()
                }
            }
        }
    }
}
