# Force Mozilla/Firefox onto XWayland with XInput2 touch scrolling on Mir/Lomiri,
# and route GTK/X11 apps to maliit-xim-bridge for the native Lomiri OSK.
export MOZ_ENABLE_WAYLAND=0
export MOZ_USE_XINPUT2=1
export GTK_IM_MODULE=xim
export XMODIFIERS=@im=maliit
