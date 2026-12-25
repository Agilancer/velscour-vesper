#!/bin/bash
# The console's scripts, each against a small made-up world: updating, which way the sound goes, starting, reporting.
R=$(cd "$(dirname "$0")/.." && pwd) T=$(mktemp -d); trap 'kill $SRV 2>/dev/null; rm -rf "$T"' EXIT; bad=0
ok() { if [ "$2" = "$3" ]; then echo "ok    $1"; else echo "FAULT $1   [$2] is not [$3]"; bad=$((bad + 1)); fi; }
mkdir -p "$T"/{share,data,rel,web/repos/ann/vv/releases,web/ann/vv/releases/download/v0.9.0,sys}; echo 0.1.0 >"$T/share/version"; echo updates=ann/vv >"$T/share/settings.default"

# ---- vesper-update ----
( cd "$T/web" && exec python3 -m http.server --bind 127.0.0.1 7788 >/dev/null 2>&1 ) & SRV=$!; for _ in $(seq 50); do curl -s -o /dev/null http://127.0.0.1:7788/ && break; sleep .1; done
up() { no_proxy=127.0.0.1 VV_SHARE=$T/share VV_DATA=$T/data VV_SYSTEM=$T/sys VV_API=http://127.0.0.1:7788 VV_RELEASES=http://127.0.0.1:7788 "$R/system/bin/vesper-update" >"$T/log" 2>&1; echo $?; }
rel() { mkdir -p "$T/rel/lib" "$T/rel/share"; printf '#!/bin/sh\necho %s\n' "$1" >"$T/rel/lib/vesperd"; chmod +x "$T/rel/lib/vesperd"; echo "$1" >"$T/rel/share/version"; echo "$2" >"$T/rel/needs_os"; d=$T/web/ann/vv/releases/download/v$1; mkdir -p "$d"; tar -C "$T/rel" -cJf "$d/vesper-system-arm64.tar.xz" .; (cd "$d" && sha256sum vesper-system-arm64.tar.xz >vesper-system-arm64.tar.xz.sha256); printf '{"url":"x","tag_name":"v%s","name":"The \\"tag_name\\": one","assets":[]}' "$1" >"$T/web/repos/ann/vv/releases/latest"; }
ok "update: no release yet" "$(up)" 3
rel 0.1.0 0; ok "update: this is the newest" "$(up)" 10; rel 0.0.9 0; ok "update: an older one is no update" "$(up)" 10
rel 0.10.0 0; ok "update: a newer one is fetched" "$(up)" 0; ok "update: and stands ready" "$(readlink "$T/sys/current") $("$T/sys/current/lib/vesperd")" "0.10.0 0.10.0"; ok "update: once" "$(up)" 0
rel 0.11.0 0; echo x >>"$T/web/ann/vv/releases/download/v0.11.0/vesper-system-arm64.tar.xz"; ok "update: a damaged one is refused" "$(up)" 5; ok "update: and the old one stays" "$(readlink "$T/sys/current")" 0.10.0
rel 0.12.0 99; ok "update: one that needs a newer card" "$(up)" 11; rel 0.13.0 0; up >/dev/null; ok "update: old ones are cleared away" "$(ls "$T/sys" | tr '\n' ' ')" "0.13.0 current "; ls -d "$T/sys/coming" 2>/dev/null
mv "$T/share" "$T/own"; mkdir -p "$T/sys/0.13.0/share"; echo 0.13.0 >"$T/sys/0.13.0/share/version"; echo updates=ann/vv >"$T/sys/0.13.0/share/settings.default"; ln -s sys/0.13.0/share "$T/share"; rel 0.14.0 0; ok "update: a console that runs an update takes the next" "$(up)" 0; ok "update: and what it runs from stays until then" "$(ls "$T/sys" | tr '\n' ' ')" "0.13.0 0.14.0 current "; rm "$T/share"; mv "$T/own" "$T/share"

# ---- vesper-sound ----
snd() { rm -rf "$T/drm"; for c in $2; do mkdir -p "$T/drm/${c%=*}"; echo "${c#*=}" >"$T/drm/${c%=*}/status"; done; printf '%b' "$3" >"$T/cards"; echo "sound_out=$1" >"$T/data/settings.conf"; VV_SHARE=$T/share VV_DATA=$T/data VV_ASOUND=$T/cards VV_DRM=$T/drm "$R/system/bin/vesper-sound" 2>/dev/null; sed -n 's/defaults.pcm.card //p' /run/vesper-etc/asound.conf; }
P3=' 0 [Headphones     ]: bcm2835_headpho - bcm2835 Headphones\n                      bcm2835 Headphones\n 1 [vc4hdmi        ]: vc4-hdmi - vc4-hdmi\n                      vc4-hdmi\n'; P5=' 0 [vc4hdmi0       ]: vc4-hdmi - vc4-hdmi-0\n                      vc4-hdmi-0\n 1 [vc4hdmi1       ]: vc4-hdmi - vc4-hdmi-1\n                      vc4-hdmi-1\n'; US=' 2 [Headset        ]: USB-Audio - USB Headset\n                      Some USB Headset\n'
if [ "$(id -u)" = 0 ]; then
ok "sound: Pi 3, a screen" "$(snd auto card0-HDMI-A-1=connected "$P3")" 1; ok "sound: Pi 3, the screen has not been found yet" "$(snd auto "" "$P3")" 1; ok "sound: Pi 3, no screen" "$(snd auto card0-HDMI-A-1=disconnected "$P3")" 0; ok "sound: Pi 3, headphones asked for" "$(snd headphones card0-HDMI-A-1=connected "$P3")" 0
ok "sound: Pi 5, the second socket" "$(snd auto "card1-HDMI-A-1=disconnected card1-HDMI-A-2=connected" "$P5")" 1; ok "sound: Pi 5, both sockets" "$(snd auto "card1-HDMI-A-1=connected card1-HDMI-A-2=connected" "$P5")" 0; ok "sound: Pi 5 has no headphone socket, a USB one will do" "$(snd headphones card1-HDMI-A-1=connected "$P5$US")" 2; ok "sound: no card yet" "$(snd auto card0-HDMI-A-1=connected '')" 0
fi

# ---- vesper-screen: which size of a real television's list ----
mkdir -p "$T/bin"; cat >"$T/bin/wlr-randr" <<'W'
#!/bin/sh
[ $# -gt 0 ] && { echo "$*" >>"$SAID"; exit 0; }
cat "$LIST"
W
chmod +x "$T/bin/wlr-randr"; export SAID=$T/said LIST=$T/list
printf 'HDMI-A-1 "LG 4K"\n  Physical size: 1600x900 mm\n  Enabled: yes\n  Modes:\n    3840x2160 px, 60.000000 Hz (preferred, current)\n    1920x1080 px, 120.000000 Hz\n    1920x1080 px, 60.000000 Hz\n    1920x1080 px, 59.939999 Hz\n    1920x1080 px, 24.000000 Hz\n    1280x1024 px, 60.019999 Hz\n    1280x720 px, 60.000000 Hz\n    1280x720 px, 50.000000 Hz\n    1024x768 px, 60.003000 Hz\n    720x480 px, 59.939999 Hz\n  Position: 0,0\n' >"$T/list"
scr() { : >"$SAID"; echo "screen=$1" >"$T/data/settings.conf"; PATH=$T/bin:$PATH VV_DATA=$T/data "$R/system/bin/vesper-screen" $2 2>/dev/null; cat "$SAID"; }
ok "screen: never 4K" "$(scr auto)" "--output HDMI-A-1 --mode 1920x1080@60.000000"; ok "screen: 720 when asked" "$(scr 720)" "--output HDMI-A-1 --mode 1280x720@60.000000"
ok "screen: a game has the size it is made for" "$(scr auto 720)" "--output HDMI-A-1 --mode 1280x720@60.000000"; ok "screen: what the owner set comes first" "$(scr 1080 720)" "--output HDMI-A-1 --mode 1920x1080@60.000000"
printf 'HDMI-A-1 "old"\n  Modes:\n    1024x768 px, 60.003000 Hz (preferred, current)\n    800x600 px, 60.317001 Hz\n' >"$T/list"; ok "screen: an old monitor keeps what it has, and is not made to blink" "$(scr auto)" ""
echo "$bad faults"; exit $((bad > 0))
