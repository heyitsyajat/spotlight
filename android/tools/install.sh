#!/usr/bin/env bash
# Installs the Spotlight test APK over adb and pre-grants the three permissions the
# island needs, so the phone never has to go through the browser installer (where
# Play Protect's sideload gate lives).
#
#   ./install.sh [/path/to/spotlight-android-test.apk]
#
# Requires adb with USB debugging enabled on the phone.
set -ua

PKG="com.spotlight.island"
LISTENER="$PKG/$PKG.service.IslandNotificationService"

APK="${1:-$HOME/Downloads/spotlight-android-test.apk}"

say() { printf '\n== %s\n' "$1"; }
die() { printf 'error: %s\n' "$1" >&2; exit 1; }

command -v adb >/dev/null 2>&1 || die "adb not found. Install Android platform-tools and put it on PATH."
[ -f "$APK" ] || die "APK not found: $APK (pass the path as the first argument)"

say "Devices"
adb devices | sed '1d' | grep -w device >/dev/null || die "no device in 'device' state — unlock the phone and accept the USB debugging prompt"

say "Installing $APK"
OUT=$(adb install -r -d "$APK" 2>&1) || true
echo "$OUT"
case "$OUT" in
    *INSTALL_FAILED_UPDATE_INCOMPATIBLE*)
        # The previously installed build was signed with a different key.
        say "Signature changed — removing the old build first"
        adb uninstall "$PKG" >/dev/null 2>&1 || true
        adb install -d "$APK" || die "install failed after uninstall"
        ;;
    *Success*|*success*) ;;
    *) die "install failed — see the output above" ;;
esac

say "Granting permissions"
adb shell pm grant "$PKG" android.permission.POST_NOTIFICATIONS >/dev/null 2>&1 \
    && echo "  notifications: granted" || echo "  notifications: grant by hand in the app"
adb shell appops set "$PKG" SYSTEM_ALERT_WINDOW allow >/dev/null 2>&1 \
    && echo "  display over other apps: granted" || echo "  display over other apps: grant by hand in Settings"
adb shell cmd notification allow_listener "$LISTENER" >/dev/null 2>&1 \
    && echo "  notification access: granted" || echo "  notification access: grant by hand in Settings"

say "Launching"
adb shell am start -n "$PKG/.MainActivity" >/dev/null 2>&1 || true
echo "Done."
