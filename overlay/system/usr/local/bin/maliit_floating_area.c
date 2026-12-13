#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stddef.h>

/*
 * libmaliit_floating_area.so
 *
 * Preloaded exclusively into maliit-server.service via systemd drop-in.
 *
 * When lomiri-keyboard is in floating landscape mode, Keyboard.qml reports the
 * floating card's bounding box (with x >= floatMargin > 0) to maliit_geometry.
 * maliit-server uses that rect for BOTH:
 *   1. QWindow::setMask() / Mir input region (needed for touch & static blur)
 *   2. DBusInputContextConnection::updateInputMethodArea() -> tells focused Qt
 *      apps Qt.inputMethod.keyboardRectangle (which causes MainView, Terminal,
 *      and Dialogs to shrink their viewport vertically as if a full-width
 *      docked keyboard were covering the bottom of the screen).
 *
 * This shim leaves QWindow::setMask() untouched while reporting an empty
 * QRegion to client apps whenever the OSK rect is floating (x1 > 0 and valid),
 * so apps like Terminal keep their full layout while floating, yet still anchor
 * normally above the docked keyboard in portrait mode (where x1 == 0).
 */

typedef struct {
    int32_t x1;
    int32_t y1;
    int32_t x2;
    int32_t y2;
} qt_rect_t;

typedef struct {
    void *d;
} qt_region_t;

typedef void (*update_area_fn)(void *self, const qt_region_t *region);
typedef qt_rect_t (*bounding_rect_fn)(const qt_region_t *region);
typedef void (*region_ctor_fn)(qt_region_t *region);
typedef void (*region_dtor_fn)(qt_region_t *region);

void _ZN26DBusInputContextConnection21updateInputMethodAreaERK7QRegion(
    void *self, const qt_region_t *region)
{
    static update_area_fn real_update = NULL;
    static bounding_rect_fn real_bounding_rect = NULL;
    static region_ctor_fn real_region_ctor = NULL;
    static region_dtor_fn real_region_dtor = NULL;

    if (!real_update) {
        real_update = (update_area_fn)dlsym(
            RTLD_NEXT,
            "_ZN26DBusInputContextConnection21updateInputMethodAreaERK7QRegion");
    }
    if (!real_bounding_rect) {
        real_bounding_rect = (bounding_rect_fn)dlsym(
            RTLD_DEFAULT, "_ZNK7QRegion12boundingRectEv");
    }
    if (!real_region_ctor) {
        real_region_ctor = (region_ctor_fn)dlsym(RTLD_DEFAULT, "_ZN7QRegionC1Ev");
    }
    if (!real_region_dtor) {
        real_region_dtor = (region_dtor_fn)dlsym(RTLD_DEFAULT, "_ZN7QRegionD1Ev");
    }

    if (!real_update) {
        return;
    }

    if (region && real_bounding_rect && real_region_ctor && real_region_dtor) {
        qt_rect_t r = real_bounding_rect(region);
        int valid = (r.x2 >= r.x1) && (r.y2 >= r.y1);
        /* Floating OSK always has x1 >= floatMargin (> 0); docked OSK has x1 == 0 */
        if (valid && r.x1 > 0) {
            qt_region_t empty_region;
            real_region_ctor(&empty_region);
            real_update(self, &empty_region);
            real_region_dtor(&empty_region);
            return;
        }
    }

    real_update(self, region);
}
