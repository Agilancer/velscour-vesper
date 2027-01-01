#!/bin/bash
# image/build.sh [out folder]: the whole card, from Debian's and Raspberry Pi's own packages, for every 64-bit Pi.
# Run as root on 64-bit ARM, in a Debian trixie that is allowed to chroot (.github/workflows/console.yml does; or
#   docker run --rm --privileged -v "$PWD:/src" -w /src debian:trixie image/build.sh).
# No loop devices: every file system is made from a folder. What comes out:
#   vesper-<version>.img.xz        to be written to a card      vesper-system-arm64.tar.xz   what vesper-update fetches
# FLAVOUR=pi5 makes the card for the Raspberry Pi 5 alone (5, 500, Compute Module 5) instead: every program, emulator and game made for its processor (a Cortex-A76, whose words a Pi 3 or 4 does not know),
# its device trees and no others. It comes out as vesper-<version>-pi5.img.xz and vesper-system-pi5.tar.xz, and a console written from it fetches the latter (share/flavour says which).
# Both cards have parts of the same size, so that one may be written over the other and /data be found again.
set -Eeuo pipefail; trap 'echo "build.sh stopped at line $LINENO: $BASH_COMMAND" >&2' ERR
cd "$(dirname "$0")/.."; SRC=$PWD OUT=$(mkdir -p "${1:-out}" && cd "${1:-out}" && pwd) W=${WORK:-/tmp/vesper-image}; R=$W/root SUITE=trixie ID=56564341
export DEBIAN_FRONTEND=noninteractive LC_ALL=C.UTF-8 SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git log -1 --format=%ct 2>/dev/null || date +%s)}
step() { echo; echo "==== $* ($(date +%T))"; }
[ "$(uname -m)" = aarch64 ] && [ "$(id -u)" = 0 ] || { echo "as root, on 64-bit ARM" >&2; exit 1; }
rm -rf "$W"; mkdir -p "$W" "$R"; VERSION=$(sed -n 's/^#define VV_VERSION "\(.*\)"/\1/p' src/common.h); FLAVOUR=${FLAVOUR:-arm64}
case $FLAVOUR in arm64) CPU=cortex-a53 TAIL=""; unset VV_CPU ;; pi5) CPU=cortex-a76 TAIL=-pi5; export VV_CPU=$CPU ;; *) echo "FLAVOUR is arm64 (every 64-bit Pi) or pi5" >&2; exit 1 ;; esac; echo "the card for: $FLAVOUR ($CPU)"

step "tools"
apt-get update -qq; apt-get install -y -qq --no-install-recommends ca-certificates curl gnupg mmdebstrap gcc make pkgconf libc6-dev libcurl4-openssl-dev libssl-dev zlib1g-dev libwayland-dev libegl-dev libgles-dev libasound2-dev libsystemd-dev wayland-protocols libwayland-bin mtools dosfstools e2fsprogs fdisk xz-utils cpio python3-pil kmod libmpg123-dev libdeflate-dev libudev-dev nasm nodejs python3-fonttools git libjavascriptcoregtk-4.1-dev g++ cmake patch libxkbcommon-dev >/dev/null

step "Raspberry Pi's packages, and the key they are signed with"
RPI=https://archive.raspberrypi.com/debian KEY=CF8A1AF502A2AA2D763BAE7E82B129927FA3303E
ring=$(curl -fsSL "$RPI/pool/main/r/raspberrypi-archive-keyring/" | grep -oE 'raspberrypi-archive-keyring_[^"<>]*_all\.deb' | sort -uV | tail -1); curl -fsSL -o "$W/ring.deb" "$RPI/pool/main/r/raspberrypi-archive-keyring/$ring"; dpkg-deb -x "$W/ring.deb" "$W/ring"
f=$(find "$W/ring/usr/share/keyrings" -type f | head -1); gpg --batch --show-keys --with-colons "$f" 2>/dev/null | grep -q "^fpr:*$KEY:" || { echo "$ring does not hold the key it should"; exit 1; }
install -m644 "$f" /usr/share/keyrings/raspberrypi.pgp; echo "deb [signed-by=/usr/share/keyrings/raspberrypi.pgp] $RPI $SUITE main" >/etc/apt/sources.list.d/rpi.list
printf 'Package: *\nPin: origin archive.raspberrypi.com\nPin-Priority: 600\n' >/etc/apt/preferences.d/rpi; apt-get update -qq
apt-cache policy linux-image-rpi-v8 chromium cage libgl1-mesa-dri raspi-firmware | grep -E '^[a-z]|Candidate'

step "the console's own programs"
make -s clean; make -j"$(nproc)" CFLAGS="-O2 -pipe -mcpu=$CPU -fstack-protector-strong -D_FORTIFY_SOURCE=2" LDFLAGS="-Wl,-O1,--as-needed,-z,relro,-z,now -s" 2>&1 | grep -E 'warning|error' || true; ls -l build/vesperd build/vesper-web build/vesper-ui build/aces-game build/jwj-game build/vesperwrithe-game

step "the emulators for the consoles of old (CORES: where they are kept from one build to the next)"
CORES=${CORES:-$W/cores}; tools/cores.sh "$W/cores-src" "$CORES"; rm -rf build/cores; mkdir -p build/cores; cp -r "$CORES"/* build/cores/; [ "$(find build/cores -maxdepth 1 -name '*.so' | wc -l)" = 16 ]; du -sh build/cores

step "games made elsewhere, from their own sources (PORTS: where they are kept from one build to the next)"
PORTS=${PORTS:-$W/ports}; tools/cdogs.sh "$W/cdogs-src" "$PORTS/cdogs" "$PORTS/sdl"; rm -rf build/cdogs; cp -R "$PORTS/cdogs" build/cdogs; du -sh build/cdogs
apt-get install -y -qq --no-install-recommends cc65 bison flex rustup >/dev/null; tools/homebrew.sh "$W/homebrew-src" "$PORTS/homebrew"; rm -rf build/homebrew; cp -R "$PORTS/homebrew" build/homebrew

step "its own games: Aces of the Hollow, out of the browser game's art; Jump World Jamie and Vesperwrithe, whole, for the player of browser games"
tools/game_fetch.sh aces "$W/aces-src"; python3 tools/aces_pack.py "$W/aces-src" build/aces | tail -4; du -sh build/aces; node tests/aces_parity.mjs "$W/aces-src" 24 | tail -3   # (and its rules, on this kind of processor, against the browser's)
tools/game_fetch.sh jwj "$W/jwj-src"; python3 tools/jwj_pack.py "$W/jwj-src" build/jwj; python3 tools/jwj_bake.py build/jwj; du -sh build/jwj
tools/esbuild.sh build/esbuild; tools/game_fetch.sh vesperwrithe "$W/vw-src"; tools/vw_pack.sh "$W/vw-src" build/vesperwrithe
step "the screensaver's cast, and the sounds there are to choose from, out of those three games, Secret Handshake Z and Velscour"
python3 tools/show_bake.py build/vesperwrithe build/jwj build/show build/aces; python3 tools/show_guests.py "$W/guests-src" build/show; python3 tests/show_test.py build/show/cast.txt; python3 tools/sound_bake.py build/vesperwrithe build/jwj build/aces build/sounds

step "the system"
P=systemd,systemd-sysv,udev,dbus,systemd-resolved,systemd-timesyncd,libnss-resolve,kmod,util-linux,mount,fdisk,e2fsprogs,procps,iwd,bluez,seatd,cage,wlr-randr
P+=,libgl1-mesa-dri,libegl1,libegl-mesa0,libgles2,libwayland-egl1,libgbm1,chromium,chromium-sandbox,fonts-dejavu-core,ca-certificates,curl,xz-utils,tzdata,libasound2t64,libasound2-data,libcurl4t64,libsystemd0,libmpg123-0t64,libjavascriptcoregtk-4.1-0,firmware-brcm80211,wireless-regdb,bluez-firmware
mmdebstrap --mode=root --variant=essential --architectures=arm64 --components="main contrib non-free non-free-firmware" --include="$P" \
  --aptopt='APT::Install-Recommends "false"' --aptopt='Acquire::Languages "none"' --dpkgopt='path-exclude=/usr/share/man/*' --dpkgopt='path-exclude=/usr/share/doc/*' --dpkgopt='path-exclude=/usr/share/locale/*' --dpkgopt='path-exclude=/usr/share/info/*' --dpkgopt='path-exclude=/usr/share/lintian/*' --dpkgopt='path-exclude=/usr/share/bash-completion/*' \
  --setup-hook='mkdir -p "$1/etc/apt/preferences.d" "$1/usr/share/keyrings"; cp /etc/apt/preferences.d/rpi "$1/etc/apt/preferences.d/"; cp /usr/share/keyrings/raspberrypi.pgp "$1/usr/share/keyrings/"' \
  "$SUITE" "$R" "deb http://deb.debian.org/debian $SUITE main contrib non-free non-free-firmware" "deb http://deb.debian.org/debian $SUITE-updates main contrib non-free non-free-firmware" "deb http://deb.debian.org/debian-security $SUITE-security main contrib non-free non-free-firmware" "deb [signed-by=/usr/share/keyrings/raspberrypi.pgp] $RPI $SUITE main" 2>&1 | grep -vE '^(Get|Selecting|Preparing|Unpacking|Setting|Processing|\(Reading)' | tail -15
in_root() { chroot "$R" /usr/bin/env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin LC_ALL=C.UTF-8 "$@"; }

step "the kernel (kept out of the package system: the firmware loads it itself, and there is no initramfs to build)"
mkdir -p "$W/debs" "$W/k" "$R/boot/firmware"; for m in linux-image-rpi-v8; do apt-cache depends $m | sed -n 's/.*Depends: \(linux-image-[0-9][^ ]*\)/\1/p' | head -1; done >"$W/kernels"; cat "$W/kernels"
( cd "$W/debs"; chown _apt . 2>/dev/null || true; xargs apt-get download -qq raspi-firmware rpi-splash-screen-support <"$W/kernels" ); for d in "$W"/debs/*.deb; do dpkg-deb -x "$d" "$W/k"; done
mods=$(find "$W/k" -type d -path "*lib/modules" | head -1); mkdir -p "$R/usr/lib/modules"; cp -a "$mods"/* "$R/usr/lib/modules/"; for k in "$R"/usr/lib/modules/*; do rm -f "$k/build" "$k/source"; depmod -b "$R/usr" "${k##*/}" 2>/dev/null || depmod -b "$R" "${k##*/}"; done
B=$W/boot; mkdir -p "$B/overlays"; v8=$(sed -n 1p "$W/kernels" | sed 's/^linux-image-//'); dt=$W/k/usr/lib/linux-image-$v8; fw=$(dirname "$(find "$W/k" -name start4.elf | head -1)"); cp "$W/k/boot/vmlinuz-$v8" "$B/kernel8.img"; cp "$dt"/overlays/* "$B/overlays/"
# One kernel for every Pi, the Pi 5 too (config.txt says so to it). Raspberry Pi has another for that one, whose memory comes in pages of 16 KB: a few hundredths faster at ordinary work, but the consoles that are
# emulated have pages of 4 KB, and their emulators watch over them with the processor's own. The PlayStation 2's would not run on it at all, and others lose their fast way to memory. So: 4 KB, as on the Pi 3 and 4.
if [ "$FLAVOUR" = pi5 ]; then cp "$dt"/broadcom/bcm2712*.dtb "$B/"      # (a Pi 5 starts by the program in its own memory chip: none of the older ones' start-up files or device trees is of use to it)
else cp "$dt"/broadcom/bcm27*.dtb "$B/"; cp "$fw"/{bootcode.bin,start.elf,start4.elf,start_cd.elf,start4cd.elf,fixup.dat,fixup4.dat,fixup_cd.dat,fixup4cd.dat} "$B/"; fi; cp "$fw"/LICENCE* "$B/" 2>/dev/null || true
for f in bcm2712-rpi-5-b.dtb bcm2712d0-rpi-5-b.dtb bcm2712-rpi-500.dtb bcm2712-rpi-cm5-cm5io.dtb overlays/vc4-kms-v3d-pi5.dtbo; do [ -s "$B/$f" ] || { echo "the Pi 5 would miss $f"; exit 1; }; done
for c in ARM64_4K_PAGES=y MFD_RP1= PINCTRL_RP1= MMC_SDHCI_BRCMSTB=y MACB= USB_DWC3= DRM_V3D= SENSORS_PWM_FAN=; do grep -E "^CONFIG_$c" "$W/k/boot/config-$v8" || { echo "this kernel would not do for a Pi 5: CONFIG_$c"; exit 1; }; done | tr '\n' ' '; echo      # (what a Pi 5 starts by, draws with and cools itself with)
grep -hE '^CONFIG_(LOGO|FRAMEBUFFER_CONSOLE|EXT4_FS|INPUT_UINPUT|UHID|INPUT_JOYDEV|JOYSTICK_XPAD|JOYSTICK_XPAD_FF|HID_MICROSOFT|HID_PLAYSTATION|HID_SONY|HID_NINTENDO|HID_STEAM|ZRAM|LRU_GEN|LRU_GEN_ENABLED|MMC_BCM2835|MMC_SDHCI_IPROC|MMC_SDHCI_BRCMSTB|BLK_DEV_NVME|USB_STORAGE|DRM_VC4|DRM_V3D|CGROUP_FREEZER|MAC80211_HWSIM|BT_HCIVHCI|USER_NS|CPU_FREQ_DEFAULT_GOV[A-Z_]*|ARM_RASPBERRYPI_CPUFREQ|HZ|PREEMPT|CRYPTO_LZ4|ZRAM_BACKEND_LZ4)=' "$W/k/boot/config-$v8" | tr '\n' ' '; echo; ls "$W/k/usr/share/rpi-splash-screen-support" "$W/k/usr/bin" 2>/dev/null || true; find "$W/k" -name 'configure-splash' -exec cat {} \; | head -80 || true

step "our own on top"
make -s install DESTDIR="$R"; echo "$FLAVOUR" >"$R/usr/share/vesper/flavour"; echo "$VERSION" | tee "$R/usr/share/vesper/rest.due" >"$R/usr/share/vesper/rest.here"; cp -rT image/rootfs "$R"; cp -r build/aces "$R/usr/share/aces"; cp -r build/jwj "$R/usr/share/jwj"; cp -r build/vesperwrithe "$R/usr/share/vesperwrithe"; chmod -R go=rX "$R/usr/share/vesperwrithe"; sed -i "s/@DISK@/$ID/" "$R/etc/fstab"
in_root useradd --system --user-group --uid 1000 --home-dir /data/vesper/home --no-create-home --shell /usr/sbin/nologin vesper; for g in video render audio; do in_root usermod -aG $g vesper; done; in_root passwd -l root >/dev/null
echo vesper >"$R/etc/hostname"; printf '127.0.0.1 localhost vesper\n::1 localhost\n' >"$R/etc/hosts"; : >"$R/etc/machine-id"; rm -f "$R/var/lib/dbus/machine-id"
ln -sf /run/systemd/resolve/stub-resolv.conf "$R/etc/resolv.conf"; mkdir -p "$R/etc/iwd" "$R/data"; ln -sf /run/vesper-etc/iwd.conf "$R/etc/iwd/main.conf"; ln -sf /run/vesper-etc/asound.conf "$R/etc/asound.conf"; echo "Velscour Vesper $VERSION" >"$R/etc/issue"
in_root systemctl -q enable vesper-ember vesper-data vesper seatd vesper-later.timer; in_root systemctl -q disable iwd bluetooth systemd-networkd systemd-resolved systemd-timesyncd 2>/dev/null || true   # (these five come with vesper-later.target)
mkdir -p "$R/etc/systemd/system-generators"; for g in "$R"/usr/lib/systemd/system-generators/*; do case ${g##*/} in systemd-fstab-generator|systemd-debug-generator) ;; *) ln -s /dev/null "$R/etc/systemd/system-generators/${g##*/}" ;; esac; done
in_root systemctl -q mask systemd-logind getty@tty1 console-getty getty.target systemd-networkd-wait-online apt-daily.timer apt-daily-upgrade.timer dpkg-db-backup.timer e2scrub_all.timer e2scrub_reap systemd-pcrlock-make-policy ldconfig systemd-hwdb-update systemd-update-done systemd-journal-catalog-update systemd-machine-id-commit systemd-firstboot first-boot-complete.target plymouth-start \
  systemd-hostnamed.service systemd-hostnamed.socket systemd-rfkill.service systemd-rfkill.socket systemd-random-seed systemd-pstore systemd-user-sessions systemd-network-generator systemd-networkd-persistent-storage systemd-udev-load-credentials systemd-journal-flush systemd-binfmt systemd-sysext.service systemd-sysext.socket systemd-confext systemd-tpm2-setup systemd-tpm2-setup-early systemd-pcrmachine systemd-pcrphase systemd-pcrphase-sysinit systemd-hibernate-clear \
  systemd-ask-password-console.path systemd-ask-password-wall.path systemd-creds.socket systemd-bootctl.socket modprobe@.service proc-sys-fs-binfmt_misc.automount proc-sys-fs-binfmt_misc.mount sys-kernel-config.mount sys-kernel-debug.mount sys-kernel-tracing.mount sys-fs-fuse-connections.mount dev-hugepages.mount dev-mqueue.mount systemd-tmpfiles-clean.timer fstrim.timer 2>/dev/null || true
in_root systemctl set-default -q multi-user.target
if in_root systemd-analyze verify --man=no --recursive-errors=no vesper-ember.service vesper-data.service vesper.service vesper-later.target seatd.service iwd.service bluetooth.service 2>&1 | tee /dev/stderr | grep -E 'is not executable|Unknown|not found'; then exit 1; fi   # (a service whose program is elsewhere is a console with no picture)

step "what a console has no use for"
rm -rf "$R"/var/lib/apt/* "$R"/var/cache/* "$R"/var/log/* "$R"/usr/share/{doc,man,info,locale,lintian,bug,pixmaps,gtk-doc,applications,bash-completion,zoneinfo/right,zoneinfo/posix} "$R"/usr/lib/apt "$R"/etc/apt "$R"/usr/bin/apt* "$R"/boot/{vmlinuz,initrd,config,System}* "$R"/usr/lib/python3* "$R"/usr/share/python3 "$R"/etc/chromium/master_preferences
find "$R/usr/lib/chromium/locales" -type f ! -name 'en-US*' -delete 2>/dev/null || true; find "$R/usr/share/X11/locale" -mindepth 1 -maxdepth 1 -type d ! -name 'en_US*' ! -name C -exec rm -rf {} + 2>/dev/null || true
python3 - "$R"/usr/lib/modules/* <<'P'
# (once the whole of drivers/media went, and with it the one small piece, cec, that the graphics driver needs: a Pi with no picture, and an emulator that never knew)
import os, sys
DROP = ['drivers/' + d for d in 'media iio staging/media net/wireless/ath net/wireless/intel net/wireless/marvell net/wireless/ti infiniband hwmon/pmbus'.split()] + ['fs/' + d for d in 'ocfs2 gfs2 ceph afs nfsd jfs reiserfs dlm smb xfs btrfs'.split()]
NEED = 'vc4 v3d drm_display_helper cec snd_soc_hdmi_codec snd_bcm2835 pwm_fan xpad ff_memless joydev uinput uhid hid_microsoft hid_playstation hid_sony hid_nintendo hid_steam usbhid btusb hci_uart brcmfmac zram raspberrypi_hwmon'.split()
for m in sys.argv[1:]:
    deps = {a: b.split() for a, b in (l.rstrip('\n').split(':', 1) for l in open(m + '/modules.dep'))}; out = {f for f in deps if any(f.startswith('kernel/' + d + '/') for d in DROP)}; held = {d for f, ds in deps.items() if f not in out for d in ds} & out
    for f in out - held: os.unlink(m + '/' + f)
    left = set(deps) - out | held; lost = [(f, d) for f in left for d in deps[f] if not os.path.exists(m + '/' + d)]; names = {os.path.basename(f).split('.')[0].replace('-', '_') for f in left} | {os.path.basename(l.strip()).split('.')[0].replace('-', '_') for l in open(m + '/modules.builtin')}
    print(os.path.basename(m), len(deps), 'parts,', len(out - held), 'thrown out,', len(held), 'of those folders kept for others:', ' '.join(sorted(os.path.basename(f).split('.')[0] for f in held))); miss = [n for n in NEED if n not in names]; print('not in this kernel:', miss)
    if lost or {'vc4', 'drm_display_helper'} & set(miss): sys.exit('a part of the kernel that stays needs one that is gone: %s %s' % (lost[:5], miss))
P
for k in "$R"/usr/lib/modules/*; do depmod -b "$R/usr" "${k##*/}" 2>/dev/null || depmod -b "$R" "${k##*/}"; done
in_root /usr/lib/chromium/chromium --version 2>/dev/null || in_root chromium --version || true; { cat "$R"/etc/chromium.d/* 2>/dev/null | grep -v '^#' | head -60; } || true
du -xsh "$R"; du -xk "$R/usr" --max-depth=3 | sort -rn | head -24 || true
if in_root ldd /usr/lib/vesper/vesper-ui /usr/lib/vesper/vesper-web /usr/lib/vesper/vesperd /usr/lib/vesper/aces /usr/lib/vesper/jwj /usr/lib/vesper/vesperwrithe /usr/lib/vesper/retro /usr/lib/vesper/cdogs /usr/lib/vesper/vesper-drop $(cd build/cores && printf '/usr/lib/vesper/cores/%s ' *.so) | grep 'not found'; then exit 1; fi
tools/no_llvm.sh "$R"; python3 tools/warm.py "$R"

step "the card"
python3 - "$SRC/share/art/splash.png" "$W/logo.tga" <<'P'
import sys; from PIL import Image
i = Image.open(sys.argv[1]).convert('RGB').quantize(220, dither=Image.Dither.NONE).convert('RGB'); i.save(sys.argv[2], compression=None); print('splash', i.size, len(i.getcolors(1 << 20)), 'colours')
P
mkdir -p "$W/splash/lib/firmware"; cp "$W/logo.tga" "$W/splash/lib/firmware/"; (cd "$W/splash" && find . | LC_ALL=C sort | cpio --quiet -o -H newc) >"$B/splash.cpio"
cp image/boot/config.txt image/boot/vesper.txt "$B/"; cp -r image/boot/roms "$B/"; for i in $(grep -l '^type=system' share/library/*.game); do i=${i##*/}; mkdir -p "$B/roms/${i%.game}"; done; sed "s/@DISK@/$ID/" image/boot/cmdline.txt >"$B/cmdline.txt"
IMG=$W/vesper-$VERSION$TAIL.img P1=$((256 * 2048)) P2=$((2560 * 2048)) S1=8192; S2=$((S1 + P1)); truncate -s $(((S2 + P2) * 512)) "$IMG"
printf 'label: dos\nlabel-id: 0x%s\nstart=%d, size=%d, type=c, bootable\nstart=%d, size=%d, type=83\n' $ID $S1 $P1 $S2 $P2 | sfdisk --quiet "$IMG"
truncate -s $((P1 * 512)) "$W/p1"; mkfs.vfat -F 32 -n VESPER "$W/p1" >/dev/null; mcopy -s -i "$W/p1" "$B"/* ::/; dd if="$W/p1" of="$IMG" bs=512 seek=$S1 conv=notrunc,sparse status=none
truncate -s $((P2 * 512)) "$W/p2"; mke2fs -q -t ext4 -L VVROOT -m 0 -O ^has_journal,^resize_inode -E hash_seed=56564341-0000-4000-8000-000000000001 -d "$R" "$W/p2"; dd if="$W/p2" of="$IMG" bs=1M oflag=seek_bytes seek=$((S2 * 512)) conv=notrunc,sparse status=none
sfdisk -l "$IMG"; ls -la "$B" | head -60; df -h "$W" | tail -1
mkdir -p "$W/sys/lib" "$W/sys/share"; cp -r "$R/usr/lib/vesper/." "$W/sys/lib/"; cp -r "$R/usr/share/vesper/." "$W/sys/share/"; echo "$(cat share/os)" >"$W/sys/needs_os"; [ "$(cat "$W/sys/share/flavour")" = "$FLAVOUR" ]
# An update comes in two files (system/bin/vesper-update): what the oldest updater out there can carry in its five minutes, and the rest, which only this version's own knows to ask for: the emulators that came with 0.10.0, and their tiles.
(cd "$W/sys" && for x in lib/cores/wswan.* lib/cores/ngp.* lib/cores/melonds.* lib/cores/mupen64plus_next.* lib/cores/flycast.* lib/cores/ppsspp.* lib/cores/dolphin.* lib/cores/ps2.* share/library/n64[.-]* share/library/gc[.-]* share/library/dc[.-]* share/library/ps2[.-]* share/library/wswan[.-]* share/library/psp[.-]* share/library/ngp[.-]* share/library/ngpc[.-]* share/library/ds[.-]* share/rest.here; do mkdir -p "$W/rest/${x%/*}"; mv "$x" "$W/rest/$x"; done)
for k in system rest; do d=$W/sys; [ $k = system ] || d=$W/rest; tar -C "$d" --owner=0 --group=0 --sort=name --mtime="@$SOURCE_DATE_EPOCH" -cJf "$OUT/vesper-$k-$FLAVOUR.tar.xz" .; done; du -sh "$W/sys" "$W/rest"
xz -T0 -6 -k -c "$IMG" >"$OUT/vesper-$VERSION$TAIL.img.xz"; (cd "$OUT"; for f in "vesper-system-$FLAVOUR.tar.xz" "vesper-rest-$FLAVOUR.tar.xz" "vesper-$VERSION$TAIL.img.xz"; do sha256sum "$f" >"$f.sha256"; done; ls -la)
step "done"
