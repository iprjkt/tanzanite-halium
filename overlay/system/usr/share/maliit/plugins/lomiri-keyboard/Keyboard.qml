/*
 * This file is part of Maliit plugins
 *
 * Copyright (C) 2012 Openismus GmbH
 *
 * Contact: maliit-discuss@lists.maliit.org
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * Redistributions of source code must retain the above copyright notice, this list
 * of conditions and the following disclaimer.
 * Redistributions in binary form must reproduce the above copyright notice, this list
 * of conditions and the following disclaimer in the documentation and/or other materials
 * provided with the distribution.
 * Neither the name of Nokia Corporation nor the names of its contributors may be
 * used to endorse or promote products derived from this software without specific
 * prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL
 * THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

import QtQuick 2.4
import "constants.js" as Const
import "theme_loader.js" as Theme
import "keys/"
import "keys/key_constants.js" as UI
import Lomiri.Components 1.3
import QtFeedback 5.0
import QtMultimedia 5.0

Item {
    id: fullScreenItem
    objectName: "fullScreenItem"

    property bool landscape: width > height
    readonly property bool tablet: landscape ? width >= units.gu(90) : height >= units.gu(90)
    // Gboard-style draggable floating keyboard enabled by default in landscape mode
    property bool landscapeFloatPref: true
    readonly property bool floatingMode: landscape && landscapeFloatPref
    property bool userDraggedFloat: false
    property real floatX: -1
    property real floatY: -1
    readonly property int floatMargin: units.gu(1.5)
    readonly property int floatBarHeight: units.gu(3.6)
    readonly property int floatTopPad: units.gu(0.8)

    property bool cursorSwipe: false
    property int prevSwipePositionX
    property int prevSwipePositionY
    property int cursorSwipeDuration: 5000
    property var timerSwipe: swipeTimer
    property var theme: Theme.defaultTheme

    property variant input_method: maliit_input_method
    property variant event_handler: maliit_event_handler

    function clampFloatingPosition() {
        if (!floatingMode || fullScreenItem.width <= 0 || fullScreenItem.height <= 0 || canvas.width <= 0 || canvas.height <= 0) {
            return;
        }
        var maxX = Math.max(floatMargin, fullScreenItem.width - canvas.width - floatMargin);
        var maxY = Math.max(floatMargin, fullScreenItem.height - canvas.height - floatMargin);
        if (!userDraggedFloat || floatX < 0 || floatY < 0) {
            floatX = Math.round((fullScreenItem.width - canvas.width) / 2);
            floatY = Math.round(maxY);
        } else {
            floatX = Math.round(Math.max(floatMargin, Math.min(floatX, maxX)));
            floatY = Math.round(Math.max(floatMargin, Math.min(floatY, maxY)));
        }
    }

    onXChanged: fullScreenItem.reportKeyboardVisibleRect();
    onYChanged: fullScreenItem.reportKeyboardVisibleRect();
    onWidthChanged: { fullScreenItem.clampFloatingPosition(); fullScreenItem.reportKeyboardVisibleRect(); }
    onHeightChanged: { fullScreenItem.clampFloatingPosition(); fullScreenItem.reportKeyboardVisibleRect(); }
    onFloatingModeChanged: { fullScreenItem.clampFloatingPosition(); fullScreenItem.reportKeyboardVisibleRect(); }

    Component.onCompleted: {
        Theme.load(maliit_input_method.theme);
        clampFloatingPosition();
    }

    Item {
        id: canvas
        objectName: "lomiriKeyboard" // Allow us to specify a specific keyboard within autopilot.

        x: fullScreenItem.floatingMode ? fullScreenItem.floatX : 0
        y: fullScreenItem.floatingMode ? fullScreenItem.floatY : (fullScreenItem.height - height)

        readonly property int floatingWidth: Math.round(Math.min(fullScreenItem.width * 0.48, Math.max(fullScreenItem.height * 1.12, units.gu(68))))
        readonly property int floatingKeypadHeight: Math.round(Math.min(fullScreenItem.height * 0.38, units.gu(30)))
        readonly property int baseKeypadHeight: fullScreenItem.floatingMode
            ? floatingKeypadHeight
            : Math.round(fullScreenItem.height * (fullScreenItem.landscape
                  ? (fullScreenItem.tablet ? UI.tabletKeyboardHeightLandscape : UI.phoneKeyboardHeightLandscape)
                  : (fullScreenItem.tablet ? UI.tabletKeyboardHeightPortrait : UI.phoneKeyboardHeightPortrait)))
        readonly property int floatingChromeHeight: fullScreenItem.floatingMode
            ? (fullScreenItem.floatBarHeight + fullScreenItem.floatTopPad)
            : 0

        width: fullScreenItem.floatingMode ? floatingWidth : parent.width
        height: baseKeypadHeight + wordRibbon.height + borderTop.height + floatingChromeHeight

        property int keypadHeight: baseKeypadHeight + wordRibbon.height + borderTop.height

        visible: true

        property bool wordribbon_visible: maliit_word_engine.enabled
        onWordribbon_visibleChanged: fullScreenItem.reportKeyboardVisibleRect();

        property bool languageMenuShown: false
        property bool extendedKeysShown: false

        property bool firstShow: true
        property bool hidingComplete: false

        property string layoutId: "freetext"

        onXChanged: fullScreenItem.reportKeyboardVisibleRect();
        onYChanged: fullScreenItem.reportKeyboardVisibleRect();
        onWidthChanged: { fullScreenItem.clampFloatingPosition(); fullScreenItem.reportKeyboardVisibleRect(); }
        onHeightChanged: { fullScreenItem.clampFloatingPosition(); fullScreenItem.reportKeyboardVisibleRect(); }

        opacity: maliit_input_method.opacity

        MouseArea {
            id: swipeArea

            property int jumpBackThreshold: units.gu(10)

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: (parent.height - canvas.keypadHeight) + wordRibbon.height +
                    borderTop.height

            drag.target: keyboardSurface
            drag.axis: Drag.YAxis;
            drag.minimumY: 0
            drag.maximumY: parent.height
            //fix for lp:1277186
            //only filter children when wordRibbon visible
            drag.filterChildren: wordRibbon.visible
            // Avoid conflict with extended key swipe selection, cursor swipe mode, and floating drag bar
            enabled: !canvas.extendedKeysShown && !fullScreenItem.cursorSwipe && !fullScreenItem.floatingMode

            onReleased: {
                if (keyboardSurface.y > jumpBackThreshold) {
                    maliit_geometry.shown = false;
                } else {
                    bounceBackAnimation.from = keyboardSurface.y
                    bounceBackAnimation.start();
                }
            }

            Item {
                id: keyboardSurface
                objectName: "keyboardSurface"

                x:0
                y:0
                width: parent.width
                height: canvas.height

                onXChanged: fullScreenItem.reportKeyboardVisibleRect();
                onYChanged: fullScreenItem.reportKeyboardVisibleRect();
                onWidthChanged: fullScreenItem.reportKeyboardVisibleRect();
                onHeightChanged: fullScreenItem.reportKeyboardVisibleRect();

                Rectangle {
                    id: floatingFrame
                    visible: fullScreenItem.floatingMode
                    anchors.fill: parent
                    radius: units.gu(1.5)
                    color: fullScreenItem.theme.backgroundColor
                    border.width: units.dp(1.5)
                    border.color: fullScreenItem.theme.dividerColor
                }

                Rectangle {
                    visible: !fullScreenItem.floatingMode
                    width: parent.width
                    height: units.dp(1)
                    color: fullScreenItem.theme.dividerColor
                    anchors.bottom: wordRibbon.visible ? wordRibbon.top : keyboardComp.top
                }

                WordRibbon {
                    id: wordRibbon
                    objectName: "wordRibbon"

                    visible: canvas.wordribbon_visible

                    anchors.bottom: keyboardComp.top
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width - (fullScreenItem.floatingMode ? units.gu(1.2) : 0)

                    height: canvas.wordribbon_visible ? (fullScreenItem.floatingMode ? units.gu(3.6)
                                                                                     : (fullScreenItem.tablet ? units.gu(UI.tabletWordribbonHeight)
                                                                                                              : units.gu(UI.phoneWordribbonHeight)))
                                                      : 0
                    onHeightChanged: fullScreenItem.reportKeyboardVisibleRect();
                }
                //TODO: Sets the theme for all UITK components used in the OSK. Replace those components to remove the need for this.
                ActionItem {
                    id: dummy
                    
                    visible: false
                    theme.name: fullScreenItem.theme.toolkitTheme
                }                
                
                ActionsToolbar {
                    id: toolbar
                    objectName: "actionsToolbar"
                    
                    z: 1
                    visible: fullScreenItem.cursorSwipe
                    height: fullScreenItem.tablet ? units.gu(UI.tabletWordribbonHeight) : units.gu(UI.phoneWordribbonHeight)
                    state: wordRibbon.visible ? "wordribbon" : "top"
                }
                    

                Item {
                    id: keyboardComp
                    objectName: "keyboardComp"

                    height: canvas.keypadHeight - wordRibbon.height + keypad.anchors.topMargin
                    width: parent.width
                    anchors.bottom: floatingBar.visible ? floatingBar.top : parent.bottom

                    onHeightChanged: fullScreenItem.reportKeyboardVisibleRect();

                    Rectangle {
                        id: background

                        visible: !fullScreenItem.floatingMode
                        anchors.fill: parent

                        color: fullScreenItem.theme.backgroundColor
                    }
                
                    Item {
                        id: borderTop
                        width: parent.width
                        anchors.top: parent.top.bottom
                        height: wordRibbon.visible ? 0 : units.gu(UI.top_margin)
                    }

                    KeyboardContainer {
                        id: keypad

                        anchors.top: borderTop.bottom
                        anchors.bottom: background.bottom
                        anchors.bottomMargin: fullScreenItem.floatingMode ? units.gu(0.5) : units.gu(UI.bottom_margin)
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: fullScreenItem.floatingMode ? units.gu(0.5) : 0
                        anchors.rightMargin: fullScreenItem.floatingMode ? units.gu(0.5) : 0
                        hideKeyLabels: fullScreenItem.cursorSwipe

                        onPopoverEnabledChanged: fullScreenItem.reportKeyboardVisibleRect();
                    }

                    LanguageMenu {
                        id: languageMenu
                        objectName: "languageMenu"
                        anchors.centerIn: parent
                        height: contentHeight > keypad.height ? keypad.height : contentHeight
                        width: units.gu(30);
                        enabled: canvas.languageMenuShown
                        visible: canvas.languageMenuShown
                    }
                } // keyboardComp

                // Gboard-style floating bottom bar: dock toggle, 2D drag handle pill, and hide button
                Item {
                    id: floatingBar
                    objectName: "floatingBar"

                    visible: fullScreenItem.floatingMode
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: visible ? fullScreenItem.floatBarHeight : 0

                    Rectangle {
                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: units.gu(1.2)
                        anchors.rightMargin: units.gu(1.2)
                        height: units.dp(1)
                        color: fullScreenItem.theme.dividerColor
                        opacity: 0.55
                    }

                    Rectangle {
                        id: dockBtn
                        anchors.left: parent.left
                        anchors.leftMargin: units.gu(0.8)
                        anchors.verticalCenter: parent.verticalCenter
                        width: units.gu(4.6)
                        height: units.gu(2.8)
                        radius: units.gu(0.8)
                        color: dockMouseArea.pressed ? fullScreenItem.theme.actionKeyPressedColor : "transparent"

                        Icon {
                            anchors.centerIn: parent
                            width: units.gu(2)
                            height: units.gu(2)
                            name: "view-fullscreen"
                            color: fullScreenItem.theme.fontColor
                            opacity: 0.75
                        }

                        MouseArea {
                            id: dockMouseArea
                            anchors.fill: parent
                            onClicked: {
                                fullScreenItem.keyFeedback();
                                fullScreenItem.landscapeFloatPref = false;
                            }
                        }
                    }

                    Item {
                        id: dragHandleArea
                        anchors.left: dockBtn.right
                        anchors.right: hideBtn.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom

                        Rectangle {
                            anchors.centerIn: parent
                            width: units.gu(8.5)
                            height: units.gu(0.55)
                            radius: height / 2
                            color: fullScreenItem.theme.fontColor
                            opacity: dragMouseArea.pressed ? 0.85 : 0.45
                        }

                        MouseArea {
                            id: dragMouseArea
                            anchors.fill: parent

                            property real pressGlobalX: 0
                            property real pressGlobalY: 0
                            property real startFloatX: 0
                            property real startFloatY: 0

                            onPressed: {
                                var pt = mapToItem(fullScreenItem, mouse.x, mouse.y);
                                pressGlobalX = pt.x;
                                pressGlobalY = pt.y;
                                startFloatX = fullScreenItem.floatX;
                                startFloatY = fullScreenItem.floatY;
                            }

                            onPositionChanged: {
                                if (!pressed) {
                                    return;
                                }
                                var pt = mapToItem(fullScreenItem, mouse.x, mouse.y);
                                var nx = startFloatX + (pt.x - pressGlobalX);
                                var ny = startFloatY + (pt.y - pressGlobalY);
                                var maxX = Math.max(fullScreenItem.floatMargin, fullScreenItem.width - canvas.width - fullScreenItem.floatMargin);
                                var maxY = Math.max(fullScreenItem.floatMargin, fullScreenItem.height - canvas.height - fullScreenItem.floatMargin);
                                fullScreenItem.userDraggedFloat = true;
                                fullScreenItem.floatX = Math.round(Math.max(fullScreenItem.floatMargin, Math.min(nx, maxX)));
                                fullScreenItem.floatY = Math.round(Math.max(fullScreenItem.floatMargin, Math.min(ny, maxY)));
                            }

                            onDoubleClicked: {
                                fullScreenItem.userDraggedFloat = false;
                                fullScreenItem.floatX = -1;
                                fullScreenItem.floatY = -1;
                                fullScreenItem.clampFloatingPosition();
                            }
                        }
                    }

                    Rectangle {
                        id: hideBtn
                        anchors.right: parent.right
                        anchors.rightMargin: units.gu(0.8)
                        anchors.verticalCenter: parent.verticalCenter
                        width: units.gu(4.6)
                        height: units.gu(2.8)
                        radius: units.gu(0.8)
                        color: hideMouseArea.pressed ? fullScreenItem.theme.actionKeyPressedColor : "transparent"

                        Icon {
                            anchors.centerIn: parent
                            width: units.gu(2)
                            height: units.gu(2)
                            name: "down"
                            color: fullScreenItem.theme.fontColor
                            opacity: 0.75
                        }

                        MouseArea {
                            id: hideMouseArea
                            anchors.fill: parent
                            onClicked: {
                                fullScreenItem.keyFeedback();
                                maliit_geometry.shown = false;
                            }
                        }
                    }
                } // floatingBar

                // Quick chip in docked landscape mode to switch back to floating mode
                Rectangle {
                    id: floatToggleChip
                    visible: fullScreenItem.landscape && !fullScreenItem.landscapeFloatPref && !fullScreenItem.cursorSwipe
                    z: 5
                    anchors.top: wordRibbon.visible ? wordRibbon.top : keyboardComp.top
                    anchors.right: parent.right
                    anchors.margins: units.gu(0.6)
                    width: units.gu(4)
                    height: units.gu(2.8)
                    radius: units.gu(0.8)
                    color: floatChipMouse.pressed ? fullScreenItem.theme.actionKeyPressedColor : fullScreenItem.theme.actionKeyColor
                    border.width: units.dp(1)
                    border.color: fullScreenItem.theme.dividerColor

                    Icon {
                        anchors.centerIn: parent
                        width: units.gu(1.8)
                        height: units.gu(1.8)
                        name: "view-restore"
                        color: fullScreenItem.theme.fontColor
                    }

                    MouseArea {
                        id: floatChipMouse
                        anchors.fill: parent
                        onClicked: {
                            fullScreenItem.keyFeedback();
                            fullScreenItem.landscapeFloatPref = true;
                        }
                    }
                }
            }
        }

        PropertyAnimation {
            id: bounceBackAnimation
            target: keyboardSurface
            properties: "y"
            easing.type: Easing.OutBounce;
            easing.overshoot: 2.0
            to: 0
        }

        state: "HIDDEN"

        states: [
            State {
                name: "SHOWN"
                PropertyChanges { target: keyboardSurface; y: 0; opacity: 1.0 }
                onCompleted: {
                    canvas.firstShow = false;
                    canvas.hidingComplete = false;
                    fullScreenItem.clampFloatingPosition();
                    fullScreenItem.reportKeyboardVisibleRect();
                }
                when: maliit_geometry.shown === true
            },

            State {
                name: "HIDDEN"
                PropertyChanges {
                    target: keyboardSurface
                    y: fullScreenItem.floatingMode ? units.gu(3) : canvas.height
                    opacity: fullScreenItem.floatingMode ? 0.0 : 1.0
                }
                onCompleted: {
                    canvas.languageMenuShown = false;
                    keypad.closeExtendedKeys();
                    keypad.activeKeypadState = "NORMAL";
                    keypad.state = "CHARACTERS";
                    maliit_input_method.close();
                    canvas.hidingComplete = true;
                    reportKeyboardVisibleRect();
                    // Switch back to the previous layout if we're in
                    // in a layout like emoji that requests switchBack
                    if (keypad.switchBack && maliit_input_method.previousLanguage) {
                        keypad.switchBack = false;
                        maliit_input_method.activeLanguage = maliit_input_method.previousLanguage;
                    }
                    
                    // Exit cursor swipe mode when the keyboard hides
                    fullScreenItem.exitSwipeMode();
                }
                // Wait for the first show operation to complete before
                // allowing hiding, as the conditions when the keyboard
                // has never been visible can trigger a hide operation
                when: maliit_geometry.shown === false && canvas.firstShow === false
            }
        ]
        transitions: Transition {
            ParallelAnimation {
                LomiriNumberAnimation { target: keyboardSurface; properties: "y"; }
                NumberAnimation { target: keyboardSurface; properties: "opacity"; duration: 150; easing.type: Easing.InOutQuad }
            }
        }

        Connections {
            target: input_method
            onActivateAutocaps: {
                if (keypad.state == "CHARACTERS" && keypad.activeKeypadState != "CAPSLOCK" && !cursorSwipe) {
                    keypad.activeKeypadState = "SHIFTED";
                    keypad.autoCapsTriggered = true;
                } else {
                    keypad.delayedAutoCaps = true;
                }
            }

            onKeyboardReset: {
                keypad.state = "CHARACTERS"
            }
            onDeactivateAutocaps: {
                if(keypad.autoCapsTriggered) {
                    keypad.activeKeypadState = "NORMAL";
                    keypad.autoCapsTriggered = false;
                }
                keypad.delayedAutoCaps = false;
            }
            onThemeChanged: Theme.load(target.theme)
        }
        
        FloatingActions {
            id: floatingActions
            objectName: "floatingActions"
            
            z: 1
            visible: fullScreenItem.cursorSwipe && !cursorSwipeArea.pressed && !bottomSwipe.pressed
        }

        MouseArea {
            id: cursorSwipeArea

            property point lastRelease
            property bool selectionMode: false
            
            anchors {
                fill: parent
                topMargin: toolbar.height
            }
            
            enabled: cursorSwipe

            Rectangle {
                anchors.fill: parent
                visible: parent.enabled
                color: cursorSwipeArea.selectionMode ? fullScreenItem.theme.selectionColor : fullScreenItem.theme.charKeyPressedColor
                
                Label {
                    visible: !cursorSwipeArea.pressed && !bottomSwipe.pressed
                    horizontalAlignment: Text.AlignHCenter
                    color: cursorSwipeArea.selectionMode ? LomiriColors.porcelain : fullScreenItem.theme.fontColor
                    wrapMode: Text.WordWrap
                    
                    anchors {
                        left: parent.left
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                    }
                    
                    text: cursorSwipeArea.selectionMode ? i18n.tr("Swipe to move selection") + "\n\n" + i18n.tr("Double-tap to exit selection mode")
                                : i18n.tr("Swipe to move cursor") + "\n\n" + i18n.tr("Double-tap to enter selection mode")
                }
            }
            
            function exitSelectionMode() {
                selectionMode = false
                fullScreenItem.timerSwipe.restart()
            }
            
            onSelectionModeChanged: {
                if (fullScreenItem.cursorSwipe) {
                    fullScreenItem.keyFeedback();
                }
            }
            
            onMouseXChanged: {
                processSwipe(mouseX, mouseY)
            }

            onPressed: {
                prevSwipePositionX = mouseX
                prevSwipePositionY = mouseY
                fullScreenItem.timerSwipe.stop()
            }

            onReleased: {
                if (!cursorSwipeArea.selectionMode) {
                    fullScreenItem.timerSwipe.restart()
                } else {
                    fullScreenItem.timerSwipe.stop()
                    
                    // TODO: Disabled word selection until input_method.hasSelection is fixed in QtWebEngine
                    // ubports/ubuntu-touch#1157 <https://github.com/ubports/ubuntu-touch/issues/1157>
                    /*
                    if(!input_method.hasSelection){
                        fullScreenItem.selectWord()
                        cursorSwipeArea.selectionMode = false
                        fullScreenItem.timerSwipe.restart()
                    }
                    */
                }

                lastRelease = Qt.point(mouse.x, mouse.y)
            }
            
            onDoubleClicked: {
                // We avoid triggering double click accidentally by using a threshold
                var xReleaseDiff = Math.abs(lastRelease.x - mouse.x)
                var yReleaseDiff = Math.abs(lastRelease.y - mouse.y)

                var threshold = units.gu(2)

                if (xReleaseDiff < threshold && yReleaseDiff < threshold) {
                    if (!cursorSwipeArea.selectionMode) {
                        cursorSwipeArea.selectionMode = true
                        fullScreenItem.timerSwipe.stop()
                    } else {
                        exitSelectionMode();
                    }
                }
            }
        }
        
        SwipeArea{
            id: bottomSwipe
            
            property bool draggingCustom: distance >= units.gu(4)
            property bool readyToSwipe: false

            enabled: !fullScreenItem.floatingMode
            height: units.gu(1.5)
            anchors{
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            direction: SwipeArea.Upwards
            immediateRecognition: true

            onDraggingCustomChanged:{
                if (dragging && !fullScreenItem.cursorSwipe) {
                    readyToSwipe = false
                    swipeDelay.restart()
                    fullScreenItem.cursorSwipe = true
                }
            }

            onTouchPositionChanged: {
                if (fullScreenItem.cursorSwipe && readyToSwipe) {
                    fullScreenItem.processSwipe(touchPosition.x, touchPosition.y)
                }
            }

            onPressedChanged: {
                if (!pressed) {
                    fullScreenItem.timerSwipe.restart()
                }else{
                    fullScreenItem.timerSwipe.stop()
                }
            }
            
            Timer {
                id: swipeDelay
                interval: 100
                running: false
                onTriggered: {
                    fullScreenItem.prevSwipePositionX = bottomSwipe.touchPosition.x
                    fullScreenItem.prevSwipePositionY = bottomSwipe.touchPosition.y
                    bottomSwipe.readyToSwipe = true
                }
            }
        }

        Icon {
            id: bottomHint
            name: "toolkit_bottom-edge-hint"
            visible: !fullScreenItem.cursorSwipe && !fullScreenItem.floatingMode
            width: units.gu(3)
            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
            }
        }

    } // canvas

    Timer {
        id: swipeTimer
        interval: cursorSwipeDuration
        running: false
        onTriggered: {
            fullScreenItem.exitSwipeMode();
        }
    }
    
    onCursorSwipeChanged:{
        if (cursorSwipe && input_method.hasSelection) {
            cursorSwipeArea.selectionMode = true
        }
        
        fullScreenItem.keyFeedback();
    }
    
    SoundEffect {
        id: audioFeedback
        source: maliit_input_method.audioFeedbackSound
    }
    
    HapticsEffect {
        id: pressEffect
        attackIntensity: 0.0
        attackTime: 50
        intensity: 1.0
        duration: 10
        fadeTime: 50
        fadeIntensity: 0.0
    }
    
    Connections {
        target: maliit_input_method
        onAudioFeedbackSoundChanged: audioFeedback.source = sound;
    }
    
    function keyFeedback() {
        if (maliit_input_method.useHapticFeedback) {
            pressEffect.start()
        }
        
        if (maliit_input_method.useAudioFeedback) {
            audioFeedback.play()
        }
    }
    
    function exitSwipeMode() {
        fullScreenItem.cursorSwipe = false
        fullScreenItem.timerSwipe.stop()
        cursorSwipeArea.selectionMode = false
        
        // We only enable autocaps after cursor movement has stopped
        if (keypad.delayedAutoCaps) {
            keypad.activeKeypadState = "SHIFTED"
            keypad.delayedAutoCaps = false
        } else {
            keypad.activeKeypadState = "NORMAL"
        }
    }

    function reportKeyboardVisibleRect() {
        if (canvas.hidingComplete || (canvas.firstShow && !maliit_geometry.shown)) {
            maliit_geometry.visibleRect = Qt.rect(0, fullScreenItem.height, 0, 0);
            return;
        }

        if (fullScreenItem.floatingMode) {
            var fobj = mapFromItem(keyboardSurface, 0, 0, keyboardSurface.width, keyboardSurface.height);
            var rx = Math.max(0, Math.round(fobj.x));
            var ry = Math.max(0, Math.round(fobj.y));
            var rw = Math.min(fullScreenItem.width - rx, Math.round(fobj.width));
            var rh = Math.min(fullScreenItem.height - ry, Math.round(fobj.height));
            if (rw <= 0 || rh <= 0) {
                return;
            }
            maliit_geometry.visibleRect = Qt.rect(rx, ry, rw, rh);
            return;
        }

        var vx = 0;
        var vy = wordRibbon.y;
        var vwidth = keyboardSurface.width;
        var vheight = keyboardComp.height + wordRibbon.height;

        var obj = mapFromItem(keyboardSurface, vx, vy, vwidth, vheight);
        // Report visible height of the keyboard to support anchorToKeyboard
        obj.height = fullScreenItem.height - obj.y;

        // Work around QT bug: https://bugreports.qt-project.org/browse/QTBUG-20435
        // which results in a 0 height being reported incorrectly immediately prior
        // to the keyboard closing animation starting, which causes us to report
        // an extra visibility change for the keyboard.
        if (obj.height <= 0 && !canvas.hidingComplete) {
            return;
        }

        maliit_geometry.visibleRect = Qt.rect(obj.x, obj.y, obj.width, obj.height);
    }

    // Autopilot needs to be able to move the cursor even when the layout
    // doesn't provide arrow keys (e.g. in phone mode)
    function sendLeftKey() {
        event_handler.onKeyReleased("", "left");
    }
    function sendRightKey() {
        event_handler.onKeyReleased("", "right");
    }
    function sendUpKey() {
        event_handler.onKeyReleased("", "up");
    }
    function sendDownKey() {
        event_handler.onKeyReleased("", "down");
    }
    function sendHomeKey() {
        event_handler.onKeyReleased("", "home");
    }
    function sendEndKey() {
        event_handler.onKeyReleased("", "end");
    }
    function selectLeft() {
        event_handler.onKeyReleased("SelectPreviousChar", "keysequence");
    }
    function selectRight() {
        event_handler.onKeyReleased("SelectNextChar", "keysequence");
    }
    function selectUp() {
        event_handler.onKeyReleased("SelectPreviousLine", "keysequence");
    }
    function selectDown() {
        event_handler.onKeyReleased("SelectNextLine", "keysequence");
    }
    function selectWord() {
        event_handler.onKeyReleased("MoveToPreviousWord", "keysequence");
        event_handler.onKeyReleased("SelectNextWord", "keysequence");
    }
    function selectStartOfLine() {
        event_handler.onKeyReleased("SelectStartOfLine", "keysequence");
    }
    function selectEndOfLine() {
        event_handler.onKeyReleased("SelectEndOfLine", "keysequence");
    }
    function selectStartOfDocument() {
        event_handler.onKeyReleased("SelectStartOfDocument", "keysequence");
    }
    function selectEndOfDocument() {
        event_handler.onKeyReleased("SelectEndOfDocument", "keysequence");
    }
    function selectAll() {
        event_handler.onKeyReleased("SelectAll", "keysequence");
    }
    function moveToStartOfLine() {
        event_handler.onKeyReleased("MoveToStartOfLine", "keysequence");
    }
    function moveToEndOfLine() {
        event_handler.onKeyReleased("MoveToEndOfLine", "keysequence");
    }
    function moveToStartOfDocument() {
        event_handler.onKeyReleased("MoveToStartOfDocument", "keysequence");
    }
    function moveToEndOfDocument() {
        event_handler.onKeyReleased("MoveToEndOfDocument", "keysequence");
    }
    function redo() {
        event_handler.onKeyReleased("Redo", "keysequence");
    }
    function undo() {
        event_handler.onKeyReleased("Undo", "keysequence");
    }
    function paste() {
        event_handler.onKeyReleased("Paste", "keysequence");
    }
    function copy() {
        event_handler.onKeyReleased("Copy", "keysequence");
    }
    function cut() {
        event_handler.onKeyReleased("Cut", "keysequence");
    }

    function processSwipe(positionX, positionY) {
        // TODO: Removed input_method.surrounding* from the criteria until they are fixed in QtWebEngine
        // ubports/ubuntu-touch#1157 <https://github.com/ubports/ubuntu-touch/issues/1157>
        if (positionX < prevSwipePositionX - units.gu(1) /*&& input_method.surroundingLeft != ""*/) {
            if(cursorSwipeArea.selectionMode){
                selectLeft();
            }else{
                sendLeftKey();
            }
            prevSwipePositionX = positionX
        } else if (positionX > prevSwipePositionX + units.gu(1) /*&& input_method.surroundingRight != ""*/) {
            if(cursorSwipeArea.selectionMode){
                selectRight();
            }else{
                sendRightKey();
            }
            prevSwipePositionX = positionX
        } 

        if (positionY < prevSwipePositionY - units.gu(4)) {
            if(cursorSwipeArea.selectionMode){
                selectUp();
            }else{
                sendUpKey();
            }
            prevSwipePositionY = positionY
        } else if (positionY > prevSwipePositionY + units.gu(4)) {
            if(cursorSwipeArea.selectionMode){
                selectDown();
            }else{
                sendDownKey();
            }
            prevSwipePositionY = positionY
        }
    }

} // fullScreenItem
