#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
make -B out/sim CC="gcc -DFOS_INSTANT -DFOS_SIM_ZOOM_TEST"
gcc -O2 -Wall -Werror lcd7dtest.c -o out/lcd7dtest
out/lcd7dtest
card=$(mktemp -d)
trap 'rm -rf "$card"' EXIT
export FOS_CARD="$card/" FOS_MODE=2
mkdir -p "$card"/{DCIM/100EOS7D,ML/SETTINGS}
cp -r ../../out/fork-7D.203/ML/DARKROOM "$card/ML/"
raw="$card/DCIM/100EOS7D/IMG_0001.CR2"
cp ../../films/sample/SAMPLE.CR2 "$raw"
echo '60000 end' > "$card/test"
echo 'Canon JPEG' > "${raw%.CR2}.JPG"
run() { FOS_INSTANT_RAW="$raw" out/sim "$card/test" -; }
for size in 0 1; do
    FOS_SIZE=$size FOS_PRESET=$size FOS_REFERENCE=1 run
    FOS_SIZE=$size FOS_PRESET=$size run 2>"$card/early.log" || { cat "$card/early.log"; exit 1; }
    grep 'Custom colour ready' "$card/early.log"
    cmp "$card/ref.JPG" "$card/DCIM/INSTANT/100/F0${size}_0001.JPG"
    cmp "$card/ref.FOS" "$card/ML/INSTANT/100/F0${size}_0001.FOS"
done
cmp "$raw" ../../films/sample/SAMPLE.CR2
grep -qx 'Canon JPEG' "${raw%.CR2}.JPG"
pre="$card/ML/INSTANT/100"
test -s "$pre/F00_0001.FOS"
test -s "$pre/F01_0001.FOS"
python - "$card" <<'PY'
from pathlib import Path
from PIL import Image
import sys
files = sorted(Path(sys.argv[1]).glob('DCIM/INSTANT/100/*.JPG'))
assert [p.name for p in files] == ['F00_0001.JPG', 'F01_0001.JPG']
for f in files:
    with Image.open(f) as im:
        im.load()
        print(f.name, im.size)
        assert im.format == 'JPEG' and im.width >= 720
PY
mkdir "$card/DCIM/INSTANT/101"
cp "$card/DCIM/INSTANT/100/F00_0001.JPG" "$card/DCIM/INSTANT/101/F00_0002.JPG"
sha256sum "$card"/DCIM/INSTANT/*/*.JPG "$pre"/*.FOS > "$card/check"
python ../../tools/instant_previews.py "$card" | grep 'Created 1, kept 2, errors 0'
python ../../tools/instant_previews.py "$card" | grep 'Created 0, kept 3, errors 0'
sha256sum -c "$card/check"
cp "$pre/F00_0001.FOS" "$pre/F00_0003.FOS"
printf '300 left\n600 wl\n900 wl\n1200 right\n1500 info\n1700 set\n1900 set\n2100 menu\n2400 end\n' > "$card/test"
FOS_GALLERY=1 out/sim "$card/test" - 2>"$card/gallery.log" || { cat "$card/gallery.log"; exit 1; }
sed -n 's|.*ML/INSTANT/||p' "$card/gallery.log" | diff -u <(printf '%s\n' 101/F00_0002.FOS 100/F01_0001.FOS 100/F00_0001.FOS 101/F00_0002.FOS 100/F00_0001.FOS) -
printf '300 zin\n600 dr\n900 right\n1200 up\n1500 zout\n1800 set\n2100 dl\n2400 menu\n2600 end\n' > "$card/test"
FOS_GALLERY=1 out/sim "$card/test" - 2>"$card/zoom.log"
sed -n 's|.*ms] zoom ||p' "$card/zoom.log" | diff -u <(printf '%s\n' '1 360 240' '2 360 240' '4 360 240' '4 390 240' '4 390 220' '2 390 220' '1 360 240' '1 360 240') -
printf 'noroll\nopen shelf\n800 set\n4000 end\n' > "$card/test"
for mode in 2; do FOS_MODE=$mode out/sim "$card/test" -; done
cat > "$card/test" <<'SCENE'
roll 1 7 24
open home
800 info
1600 down
1850 down
2100 down
2350 down
2700 set
3100 set
3500 set
3900 set
4500 end
SCENE
FOS_MODE=2 out/sim "$card/test" - 2>"$card/log"
grep '^mode=' "$card/log" | diff -u <(printf 'mode=%s roll=7/24\n' 3 2 3 2) -
printf 'roll 1 7 24\nopen home\n800 set\n1500 menu\n2200 end\n' > "$card/test"
FOS_MODE=3 out/sim "$card/test" -
set -x
# Enqueue, stop mid-decode, add another job, then restart in PLAY.
echo '60000 end' > "$card/test"
FOS_STOP=1 FOS_FILE=3 run
test -s "$card/ML/BGQUEUE/Q00.JOB"
second="$card/DCIM/100EOS7D/IMG_0004.CR2"
cp "$raw" "$second"
FOS_STOP=1 FOS_FILE=4 FOS_INSTANT_RAW="$second" out/sim "$card/test" -
test -s "$card/ML/BGQUEUE/Q01.JOB"
echo '60000 end' > "$card/test"
FOS_GALLERY=1 out/sim "$card/test" - 2>"$card/resume.log"
test "$(grep -c 'Custom live preview' "$card/resume.log")" = 2
test "$(grep -c 'Custom colour ready' "$card/resume.log")" = 2
test "$(grep -c 'Custom saved' "$card/resume.log")" = 2
# F00_0003.FOS already exists from the orphan test. Leave it intact.
cmp "$pre/F00_0001.FOS" "$pre/F00_0003.FOS"
test -s "$card/DCIM/INSTANT/100/F01_0003.JPG"
test -s "$pre/F01_0003.FOS"
test -s "$card/DCIM/INSTANT/100/F00_0004.JPG"
test -z "$(find "$card/ML/BGQUEUE" -name '*.JOB')"
FOS_SILENT=1 FOS_FILE=5 run
test -s "$card/DCIM/INSTANT/100/F00_0005.JPG"
cmp "$raw" ../../films/sample/SAMPLE.CR2
mv "$raw" "$raw.saved"
if FOS_FILE=6 run; then exit 1; else test "$?" = 2; fi
test -s "$card/ML/BGQUEUE/Q00.JOB"
test ! -f "$card/DCIM/INSTANT/100/F00_0006.JPG"
