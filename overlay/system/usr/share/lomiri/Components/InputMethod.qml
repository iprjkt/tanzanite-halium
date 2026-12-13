/*
 * Copyright (C) 2014-2016 Canonical Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

import QtQuick 2.15
import QtGraphicalEffects 1.0
import Lomiri.Components 1.3
import QtMir.Application 0.1
import Lomiri.Gestures 0.1
import WindowManager 1.0

Item {
    id: root

    property Item blurSource: null

    readonly property rect visibleRect: surfaceItem.surface && visible ? surfaceItem.surface.inputBounds : Qt.rect(0, 0, 0, 0)
    readonly property bool hasVisibleRect: visible && visibleRect.width > 0 && visibleRect.height > 0
    readonly property bool isFloatingRect: hasVisibleRect && visibleRect.width < (root.width - units.gu(2))

    property var surface: root.enabled ? InputMethodManager.surface : null;

    // Static backdrop snapshot captured once when the OSK opens (zero 60fps live-blur overhead)
    ShaderEffectSource {
        id: staticBackdropSource
        visible: false
        sourceItem: root.hasVisibleRect ? root.blurSource : null
        sourceRect: Qt.rect(root.x, root.y, root.width, root.height)
        textureSize: Qt.size(
            Math.max(1, Math.round(root.width / 2)),
            Math.max(1, Math.round(root.height / 2))
        )
        live: false
        enabled: sourceItem !== null
    }

    Timer {
        id: staticBlurRefreshTimer
        interval: 30
        repeat: false
        onTriggered: {
            if (root.hasVisibleRect && staticBackdropSource.sourceItem !== null) {
                staticBackdropSource.scheduleUpdate();
            }
        }
    }

    onHasVisibleRectChanged: {
        if (hasVisibleRect) {
            staticBlurRefreshTimer.restart();
        }
    }
    onBlurSourceChanged: {
        if (hasVisibleRect) {
            staticBlurRefreshTimer.restart();
        }
    }
    onWidthChanged: {
        if (hasVisibleRect) {
            staticBlurRefreshTimer.restart();
        }
    }
    onHeightChanged: {
        if (hasVisibleRect) {
            staticBlurRefreshTimer.restart();
        }
    }

    // Rounded mask for floating landscape OSK static blur
    Rectangle {
        id: floatingBlurMask
        width: staticBlurClip.width
        height: staticBlurClip.height
        radius: units.gu(1.5)
        visible: false
    }

    // Static frosted-glass blur clipped to the active OSK visibleRect (rounded when floating)
    Item {
        id: staticBlurClip
        x: root.visibleRect.x
        y: root.visibleRect.y
        width: root.visibleRect.width
        height: root.visibleRect.height
        visible: root.blurSource !== null && root.hasVisibleRect
        clip: true

        layer.enabled: root.isFloatingRect
        layer.effect: OpacityMask {
            maskSource: floatingBlurMask
        }

        FastBlur {
            id: staticBlurEffect
            x: -staticBlurClip.x
            y: -staticBlurClip.y
            width: root.width
            height: root.height
            source: staticBackdropSource
            radius: 56
            cached: false
            transparentBorder: false
        }
    }

    MirSurfaceItem {
        id: surfaceItem
        anchors.fill: parent

        consumesInput: true

        surfaceWidth: root.enabled ? width : -1
        surfaceHeight: root.enabled ? height : -1
        surface: root.surface

        onLiveChanged: {
            if (surface !== null && !live) {
                surface = null;
            }
        }
    }

    TouchGate {
        x: root.visibleRect.x
        y: root.visibleRect.y
        width: root.visibleRect.width
        height: root.visibleRect.height

        targetItem: surfaceItem
    }

    visible: surfaceItem.surface &&
             surfaceItem.surface.visible &&
             root.enabled
}
