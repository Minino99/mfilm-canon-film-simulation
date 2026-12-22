#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
make -B out/sim CC="gcc -DFOS_INSTANT"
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
FOS_SIZE=0 run
FOS_SIZE=1 FOS_PRESET=1 run
cmp "$raw" ../../films/sample/SAMPLE.CR2
grep -qx 'Canon JPEG' "${raw%.CR2}.JPG"
test -s "$card/ML/SETTINGS/LAST.FOS"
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
mv "$raw" "$raw.saved"
if run; then exit 1; else test "$?" = 2; fi
test "$(find "$card/DCIM/INSTANT" -name '*.JPG' | wc -l)" = 2
printf 'noroll\nopen shelf\n800 set\n4000 end\n' > "$card/test"
for mode in 0 1 2; do FOS_MODE=$mode out/sim "$card/test" -; done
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
4100 end
SCENE
FOS_MODE=0 out/sim "$card/test" - 2>"$card/log"
grep '^mode=' "$card/log" | diff -u <(printf 'mode=%s roll=7/24\n' 1 2 0) -
