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
import Nemo.Configuration
import Nemo.KeepAlive
import org.asteroid.controls
import org.asteroid.skedaddle

Application {
    id: app

    centerColor: "#181f54"
    outerColor: "#031cfc"

    readonly property double kmToMiles: 0.621371
    property date now: new Date()

    /*
     * The recorder is a separate process that carries on when this one is
     * closed, which happens whenever the display goes off.
     */
    Recorder {
        id: recorder
        speakMiles: useMiles.value
        speakFrequency: announce.value
    }

    ConfigurationValue {
        id: useMiles
        key: "/skedaddle/useMiles"
        defaultValue: false
    }

    ConfigurationValue {
        id: announce
        key: "/skedaddle/announce"
        // values: 0 = off, 1 = half, 2 = whole
        defaultValue: 0
    }

    Timer {
        interval: 1000
        repeat: true
        running: true
        triggeredOnStart: true
        onTriggered: now = new Date()
    }

    LayerStack {
        id: layerStack
        firstPage: firstPageComponent
    }

    Component {
        id: firstPageComponent
        RunDisplay {}
    }

    Component {
        id: configLayer;
        Settings {}
    }

    /*
     * The recorder normally keeps the watch from sleeping by itself. If it
     * is refused, the display is all that is left to do it.
     */
    DisplayBlanking { preventBlanking: recorder.recording && !recorder.keptAwake }
}
