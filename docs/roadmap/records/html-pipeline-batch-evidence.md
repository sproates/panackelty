# HTML pipeline batch evidence

Raw latency samples, stage medians, process peak RSS and build identities for the
[batch report](html-pipeline-batch.md). Sample zero is warm-up. No timings are CI gates.

## Reproduction

Use the source revision of this record and the frozen product baseline
`247bd77aea2e45dcefb66b2db2d2d017c5c75378`. Extract its `packages/html/src`
subtree into `build/html-pipeline-batch/baseline/` using git archive. Copy
`tests/html_pipeline_profile.panack` beside that directory and change only its
HTML import to the quoted relative `baseline/packages/html/src/html.panack`.
Compile both profiles with `./bin/panack compile SOURCE -o OUTPUT`, using
`PANACKELTY_BOOTSTRAP_ROOT` at the repository root and separate disposable
`PANACKELTY_COMPILE_CACHE_DIR` directories. All native objects use the normal
optimised Makefile flags; no observer or allocation-counting build is used.

Verify both bytecode files with `./panack-vm check`. Generate the four catalogue
inputs using the candidate profile CASE `--html`, preserving the print newline
for the external loader to remove. Install only the pinned external comparison
requirements in an isolated environment. The recorded environment was reused
from the bounded diagnosis. The scripts below specify order and deadlines.

Retain document/results through the timestamp, then release each sample frame.
Do not compare these values directly with old loop-local cleanup measurements.
This batch ran on the same Mac, with no concurrent task-owned compilation/tests
during measurement. Existing preview processes were left alone.

## identities.txt

````text
3d80a8dc6b195270d645e7087f68decbe0c223da6c036ddb8c507c83b0f68aac  panack-vm
1ec999d2f885f24cd7287c006b9c470290335bab9ed8cafd87f2f336fe78301e  bootstrap/compiler-v10.bc
258694030303030704dbada4852ee699e9a09b9d9da8ad947a8102e5c4842d56  packages/html/src/document.panack
2ca654f477a8c53432d794a97fdef3f1a1f62cc164c1c561108f1f7cf6a63512  packages/html/src/query.panack
5e7f53ff3ff031affda73410373c87157e78201732c08236121a9da8aa07e633  packages/html/src/topology_slots.panack
4b76972ac294edbc6b5c23f488ab5e5fb68fa1bd3f7072b7f45c3da073588a68  tests/html_pipeline_profile.panack
07e332d510938eeef460e4d9e883eb448ab315b0aa41d0d8244893d73f3d7cf5  tests/comparisons/html_pipeline.py
a244669a432f95424ce96ccb67b02bf7b2963a8b79631fca0d4cf192b880c768  build/html-pipeline-batch/profile.bc
0a53612aaf65877c1f9f922f38a60bfdace8b2d16357d8b6b4fa16ac8e27ac7b  build/html-pipeline-batch/baseline-profile.bc
Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin25.5.0
Thread model: posix
ProductName:		macOS
ProductVersion:		26.5
BuildVersion:		25F71
Apple M5 Pro
Python 3.15.2

````

## external-versions.txt

````text
aiodns==4.0.4
aioftp==0.28.3
aiohappyeyeballs==2.7.1
aiohttp==3.14.5
aiosignal==1.4.0
attrs==26.1.0
Automat==25.4.16
beautifulsoup4==4.15.0
brotli==1.2.1
certifi==2026.11.20
cffi==2.1.1
charset-normalizer==3.5.3
constantly==23.10.4
cryptography==51.0.1
cssselect==1.6.0
defusedxml==0.7.1
filelock==4.6.2
formerly==0.1.0
frostwork==0.2.2
frozenlist==1.8.0
html5lib==1.1
hyperlink==21.0.0
idna==3.22
Incremental==24.11.0
itemadapter==0.14.0
itemloaders==1.5.0
jmespath==1.1.0
lxml==6.2.1
multidict==7.3.0
packaging==26.4
parsel==1.12.1
platformdirs==4.16.0
propcache==0.5.4
Protego==0.7.0
pycares==5.2.1
pycparser==3.12
PyDispatcher==2.0.7
pyOpenSSL==26.5.1
queuelib==1.10.0
requests==2.34.2
requests-file==3.0.1
Scrapy==2.20.0
service-identity==26.1.0
six==1.17.0
soupsieve==4.1.5
tldextract==5.4.0
Twisted==26.10.0
typing_extensions==4.16.0
urllib3==2.8.1
w3lib==2.6.0
webencodings==0.6.1
yarl==1.25.1
zope.interface==8.7

````

## measure.sh

````text
#!/bin/sh
set -eu
work=build/html-pipeline-batch
mkdir -p "$work/runs"
for name in 128 512 1024 long python-appetite python-interpreter w3c-uri rfc2606; do
  round=0
  for variant in baseline candidate candidate baseline; do
    program="$work/profile.bc"
    if [ "$variant" = baseline ]; then program="$work/baseline-profile.bc"; fi
    /usr/bin/time -l /usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 ./panack-vm run "$program" "$name" > "$work/runs/$name-$round-$variant.csv" 2> "$work/runs/$name-$round-$variant.stats"
    round=$((round+1))
  done
  for round in 0 1; do
    if [ "$round" = 0 ]; then backends='html.parser lxml html5lib parsel/lxml'; else backends='parsel/lxml html5lib lxml html.parser'; fi
    for backend in $backends; do
      file=$(printf '%s' "$backend" | tr / -)
      set -- "$backend" "$name"
      case "$name" in 128|512|1024|long) set -- "$@" "$work/$name.html";; esac
      /usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 "$work/comparison-env/bin/python" tests/comparisons/html_pipeline.py "$@" > "$work/runs/$name-$round-$file.csv"
    done
  done
  printf 'Completed %s\n' "$name"
done
if ./panack-vm run "$work/profile.bc" 128 --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then exit 1; fi
grep -qx 'extraction oracle mismatch' "$work/wrong.err"
for backend in html.parser lxml html5lib parsel/lxml; do
 if "$work/comparison-env/bin/python" tests/comparisons/html_pipeline.py "$backend" 128 "$work/128.html" --wrong > "$work/external-wrong.out" 2> "$work/external-wrong.err"; then exit 1; fi
 grep -q 'extraction oracle mismatch' "$work/external-wrong.err"
done

````

## confirm.sh

````text
#!/bin/sh
set -eu
work=build/html-pipeline-batch
if ! test -s $work/runs/512-2-html.parser.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html.parser 512 $work/512.html > $work/runs/512-2-html.parser.csv
fi
if ! test -s $work/runs/512-3-html.parser.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html.parser 512 $work/512.html > $work/runs/512-3-html.parser.csv
fi
if ! test -s $work/runs/python-appetite-2-html.parser.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html.parser python-appetite > $work/runs/python-appetite-2-html.parser.csv
fi
if ! test -s $work/runs/python-appetite-3-html.parser.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html.parser python-appetite > $work/runs/python-appetite-3-html.parser.csv
fi
if ! test -s $work/runs/python-appetite-2-html5lib.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html5lib python-appetite > $work/runs/python-appetite-2-html5lib.csv
fi
if ! test -s $work/runs/python-appetite-3-html5lib.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html5lib python-appetite > $work/runs/python-appetite-3-html5lib.csv
fi
if ! test -s $work/runs/python-appetite-2-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py lxml python-appetite > $work/runs/python-appetite-2-lxml.csv
fi
if ! test -s $work/runs/python-appetite-3-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py lxml python-appetite > $work/runs/python-appetite-3-lxml.csv
fi
if ! test -s $work/runs/python-appetite-2-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml python-appetite > $work/runs/python-appetite-2-parsel-lxml.csv
fi
if ! test -s $work/runs/python-appetite-3-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml python-appetite > $work/runs/python-appetite-3-parsel-lxml.csv
fi
if ! test -s $work/runs/python-interpreter-2-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml python-interpreter > $work/runs/python-interpreter-2-parsel-lxml.csv
fi
if ! test -s $work/runs/python-interpreter-3-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml python-interpreter > $work/runs/python-interpreter-3-parsel-lxml.csv
fi
if ! test -s $work/runs/rfc2606-2-html.parser.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html.parser rfc2606 > $work/runs/rfc2606-2-html.parser.csv
fi
if ! test -s $work/runs/rfc2606-3-html.parser.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py html.parser rfc2606 > $work/runs/rfc2606-3-html.parser.csv
fi
if ! test -s $work/runs/rfc2606-2-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py lxml rfc2606 > $work/runs/rfc2606-2-lxml.csv
fi
if ! test -s $work/runs/rfc2606-3-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py lxml rfc2606 > $work/runs/rfc2606-3-lxml.csv
fi
if ! test -s $work/runs/rfc2606-2-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml rfc2606 > $work/runs/rfc2606-2-parsel-lxml.csv
fi
if ! test -s $work/runs/rfc2606-3-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml rfc2606 > $work/runs/rfc2606-3-parsel-lxml.csv
fi
if ! test -s $work/runs/w3c-uri-2-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml w3c-uri > $work/runs/w3c-uri-2-parsel-lxml.csv
fi
if ! test -s $work/runs/w3c-uri-3-parsel-lxml.csv; then
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 $work/comparison-env/bin/python tests/comparisons/html_pipeline.py parsel/lxml w3c-uri > $work/runs/w3c-uri-3-parsel-lxml.csv
fi
if ! test -s $work/runs/rfc2606-4-baseline.csv; then
/usr/bin/time -l /usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 ./panack-vm run $work/baseline-profile.bc rfc2606 > $work/runs/rfc2606-4-baseline.csv 2> $work/runs/rfc2606-4-baseline.stats
fi
if ! test -s $work/runs/rfc2606-5-candidate.csv; then
/usr/bin/time -l /usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 ./panack-vm run $work/profile.bc rfc2606 > $work/runs/rfc2606-5-candidate.csv 2> $work/runs/rfc2606-5-candidate.stats
fi
if ! test -s $work/runs/rfc2606-6-candidate.csv; then
/usr/bin/time -l /usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 ./panack-vm run $work/profile.bc rfc2606 > $work/runs/rfc2606-6-candidate.csv 2> $work/runs/rfc2606-6-candidate.stats
fi
if ! test -s $work/runs/rfc2606-7-baseline.csv; then
/usr/bin/time -l /usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 120 ./panack-vm run $work/baseline-profile.bc rfc2606 > $work/runs/rfc2606-7-baseline.csv 2> $work/runs/rfc2606-7-baseline.stats
fi

````

## final-summary.json

````text
[
  {
    "name": "1024",
    "variant": "baseline",
    "n": 6,
    "medians_ms": [
      1986.9255,
      240.385,
      2224.0755
    ],
    "min_ms": 2191.217,
    "max_ms": 2255.729,
    "spread": 1.0294411735578903
  },
  {
    "name": "1024",
    "variant": "html.parser",
    "n": 6,
    "medians_ms": [
      41.459896
    ],
    "min_ms": 40.246166,
    "max_ms": 43.227584,
    "spread": 1.0740795533169545
  },
  {
    "name": "1024",
    "variant": "html5lib",
    "n": 6,
    "medians_ms": [
      84.9310415
    ],
    "min_ms": 83.975125,
    "max_ms": 85.589792,
    "spread": 1.0192279201727892
  },
  {
    "name": "1024",
    "variant": "lxml",
    "n": 6,
    "medians_ms": [
      34.9188955
    ],
    "min_ms": 34.685458,
    "max_ms": 35.303667,
    "spread": 1.0178232906712663
  },
  {
    "name": "1024",
    "variant": "parsel/lxml",
    "n": 6,
    "medians_ms": [
      14.15975
    ],
    "min_ms": 14.033792,
    "max_ms": 14.209916,
    "spread": 1.0125499936154105
  },
  {
    "name": "1024",
    "variant": "candidate",
    "n": 6,
    "medians_ms": [
      1386.875,
      213.1415,
      1599.238
    ],
    "min_ms": 1546.519,
    "max_ms": 1644.956,
    "spread": 1.0636506890636326
  },
  {
    "name": "128",
    "variant": "baseline",
    "n": 6,
    "medians_ms": [
      225.4105,
      28.811,
      253.7845
    ],
    "min_ms": 241.491,
    "max_ms": 267.068,
    "spread": 1.1059128497542352
  },
  {
    "name": "128",
    "variant": "html.parser",
    "n": 6,
    "medians_ms": [
      5.141708
    ],
    "min_ms": 5.105333,
    "max_ms": 5.48875,
    "spread": 1.0751012715527077
  },
  {
    "name": "128",
    "variant": "html5lib",
    "n": 6,
    "medians_ms": [
      10.6146665
    ],
    "min_ms": 10.411,
    "max_ms": 10.783292,
    "spread": 1.035759485159927
  },
  {
    "name": "128",
    "variant": "lxml",
    "n": 6,
    "medians_ms": [
      4.413688
    ],
    "min_ms": 4.376709,
    "max_ms": 4.556166,
    "spread": 1.0410027260208528
  },
  {
    "name": "128",
    "variant": "parsel/lxml",
    "n": 6,
    "medians_ms": [
      1.761
    ],
    "min_ms": 1.7455,
    "max_ms": 1.78825,
    "spread": 1.0244915496992266
  },
  {
    "name": "128",
    "variant": "candidate",
    "n": 6,
    "medians_ms": [
      164.1675,
      26.678,
      190.8455
    ],
    "min_ms": 187.606,
    "max_ms": 210.841,
    "spread": 1.1238499834760083
  },
  {
    "name": "512",
    "variant": "baseline",
    "n": 6,
    "medians_ms": [
      994.927,
      119.416,
      1112.151
    ],
    "min_ms": 1075.409,
    "max_ms": 1172.283,
    "spread": 1.090081076130105
  },
  {
    "name": "512",
    "variant": "html.parser",
    "n": 12,
    "medians_ms": [
      20.5118545
    ],
    "min_ms": 19.802708,
    "max_ms": 25.735666,
    "spread": 1.2996033673778353
  },
  {
    "name": "512",
    "variant": "html5lib",
    "n": 6,
    "medians_ms": [
      42.6644585
    ],
    "min_ms": 42.2935,
    "max_ms": 47.133583,
    "spread": 1.114440351354227
  },
  {
    "name": "512",
    "variant": "lxml",
    "n": 6,
    "medians_ms": [
      17.5027085
    ],
    "min_ms": 17.397,
    "max_ms": 17.6785,
    "spread": 1.016180950738633
  },
  {
    "name": "512",
    "variant": "parsel/lxml",
    "n": 6,
    "medians_ms": [
      7.2141245
    ],
    "min_ms": 7.084583,
    "max_ms": 7.293,
    "spread": 1.0294183863750344
  },
  {
    "name": "512",
    "variant": "candidate",
    "n": 6,
    "medians_ms": [
      677.9795,
      107.155,
      788.5875
    ],
    "min_ms": 774.688,
    "max_ms": 818.861,
    "spread": 1.0570203746540543
  },
  {
    "name": "long",
    "variant": "baseline",
    "n": 6,
    "medians_ms": [
      1727.702,
      29.726,
      1757.148
    ],
    "min_ms": 1736.443,
    "max_ms": 1771.629,
    "spread": 1.0202632623126702
  },
  {
    "name": "long",
    "variant": "html.parser",
    "n": 6,
    "medians_ms": [
      5.523188
    ],
    "min_ms": 5.4895,
    "max_ms": 5.576,
    "spread": 1.0157573549503598
  },
  {
    "name": "long",
    "variant": "html5lib",
    "n": 6,
    "medians_ms": [
      14.045875
    ],
    "min_ms": 13.959959,
    "max_ms": 14.132792,
    "spread": 1.012380623753981
  },
  {
    "name": "long",
    "variant": "lxml",
    "n": 6,
    "medians_ms": [
      4.6101665
    ],
    "min_ms": 4.465125,
    "max_ms": 4.735708,
    "spread": 1.0605991993505222
  },
  {
    "name": "long",
    "variant": "parsel/lxml",
    "n": 6,
    "medians_ms": [
      1.924583
    ],
    "min_ms": 1.881833,
    "max_ms": 1.982083,
    "spread": 1.0532725273709198
  },
  {
    "name": "long",
    "variant": "candidate",
    "n": 6,
    "medians_ms": [
      416.074,
      26.5975,
      443.677
    ],
    "min_ms": 440.531,
    "max_ms": 451.098,
    "spread": 1.0239869611900183
  },
  {
    "name": "python-appetite",
    "variant": "baseline",
    "n": 6,
    "medians_ms": [
      273.925,
      1.8185,
      275.7675
    ],
    "min_ms": 264.192,
    "max_ms": 304.767,
    "spread": 1.1535814861918605
  },
  {
    "name": "python-appetite",
    "variant": "html.parser",
    "n": 12,
    "medians_ms": [
      1.9132915
    ],
    "min_ms": 1.817959,
    "max_ms": 2.947542,
    "spread": 1.621346796049856
  },
  {
    "name": "python-appetite",
    "variant": "html5lib",
    "n": 12,
    "medians_ms": [
      4.2352505
    ],
    "min_ms": 3.950292,
    "max_ms": 5.500209,
    "spread": 1.3923550461586132
  },
  {
    "name": "python-appetite",
    "variant": "lxml",
    "n": 12,
    "medians_ms": [
      1.4526875
    ],
    "min_ms": 1.382541,
    "max_ms": 1.854542,
    "spread": 1.3414010868393775
  },
  {
    "name": "python-appetite",
    "variant": "parsel/lxml",
    "n": 12,
    "medians_ms": [
      0.219896
    ],
    "min_ms": 0.15625,
    "max_ms": 0.409208,
    "spread": 2.6189312
  },
  {
    "name": "python-appetite",
    "variant": "candidate",
    "n": 6,
    "medians_ms": [
      119.6195,
      1.617,
      121.2725
    ],
    "min_ms": 117.341,
    "max_ms": 127.124,
    "spread": 1.0833723932811208
  },
  {
    "name": "python-interpreter",
    "variant": "baseline",
    "n": 6,
    "medians_ms": [
      427.2015,
      1.908,
      429.2525
    ],
    "min_ms": 417.66,
    "max_ms": 456.488,
    "spread": 1.092965570080927
  },
  {
    "name": "python-interpreter",
    "variant": "html.parser",
    "n": 6,
    "medians_ms": [
      3.4831665
    ],
    "min_ms": 3.299667,
    "max_ms": 3.880625,
    "spread": 1.1760656454120977
  },
  {
    "name": "python-interpreter",
    "variant": "html5lib",
    "n": 6,
    "medians_ms": [
      7.456896
    ],
    "min_ms": 7.406125,
    "max_ms": 7.508459,
    "spread": 1.0138174821515975
  },
  {
    "name": "python-interpreter",
    "variant": "lxml",
    "n": 6,
    "medians_ms": [
      2.7338125
    ],
    "min_ms": 2.668541,
    "max_ms": 2.786625,
    "spread": 1.0442503975018558
  },
  {
    "name": "python-interpreter",
    "variant": "parsel/lxml",
    "n": 12,
    "medians_ms": [
      0.293479
    ],
    "min_ms": 0.266083,
    "max_ms": 0.346291,
    "spread": 1.3014397763103993
  },
  {
    "name": "python-interpreter",
    "variant": "candidate",
    "n": 6,
    "medians_ms": [
      219.294,
      1.618,
      220.912
    ],
    "min_ms": 219.329,
    "max_ms": 234.986,
    "spread": 1.0713859088401443
  },
  {
    "name": "rfc2606",
    "variant": "baseline",
    "n": 12,
    "medians_ms": [
      142.106,
      1.3185,
      143.3995
    ],
    "min_ms": 132.124,
    "max_ms": 176.557,
    "spread": 1.3362977203233326
  },
  {
    "name": "rfc2606",
    "variant": "html.parser",
    "n": 12,
    "medians_ms": [
      0.562063
    ],
    "min_ms": 0.512209,
    "max_ms": 0.661875,
    "spread": 1.292197130468227
  },
  {
    "name": "rfc2606",
    "variant": "html5lib",
    "n": 6,
    "medians_ms": [
      1.348
    ],
    "min_ms": 1.297875,
    "max_ms": 1.497667,
    "spread": 1.1539377829143793
  },
  {
    "name": "rfc2606",
    "variant": "lxml",
    "n": 12,
    "medians_ms": [
      0.4719375
    ],
    "min_ms": 0.439667,
    "max_ms": 0.573584,
    "spread": 1.304587335415212
  },
  {
    "name": "rfc2606",
    "variant": "parsel/lxml",
    "n": 12,
    "medians_ms": [
      0.094354
    ],
    "min_ms": 0.079209,
    "max_ms": 0.138166,
    "spread": 1.7443219836129733
  },
  {
    "name": "rfc2606",
    "variant": "candidate",
    "n": 12,
    "medians_ms": [
      48.983,
      1.141,
      50.076
    ],
    "min_ms": 48.612,
    "max_ms": 59.034,
    "spread": 1.214391508269563
  },
  {
    "name": "w3c-uri",
    "variant": "baseline",
    "n": 6,
    "medians_ms": [
      271.7055,
      1.461,
      273.1665
    ],
    "min_ms": 264.832,
    "max_ms": 282.608,
    "spread": 1.0671217979700338
  },
  {
    "name": "w3c-uri",
    "variant": "html.parser",
    "n": 6,
    "medians_ms": [
      1.034854
    ],
    "min_ms": 1.012417,
    "max_ms": 1.162417,
    "spread": 1.1481602936339472
  },
  {
    "name": "w3c-uri",
    "variant": "html5lib",
    "n": 6,
    "medians_ms": [
      2.413063
    ],
    "min_ms": 2.381958,
    "max_ms": 2.4895,
    "spread": 1.0451485710495316
  },
  {
    "name": "w3c-uri",
    "variant": "lxml",
    "n": 6,
    "medians_ms": [
      0.8284375
    ],
    "min_ms": 0.80125,
    "max_ms": 0.923625,
    "spread": 1.1527301092043682
  },
  {
    "name": "w3c-uri",
    "variant": "parsel/lxml",
    "n": 12,
    "medians_ms": [
      0.120167
    ],
    "min_ms": 0.086959,
    "max_ms": 0.192541,
    "spread": 2.2141583964857
  },
  {
    "name": "w3c-uri",
    "variant": "candidate",
    "n": 6,
    "medians_ms": [
      83.871,
      1.3025,
      85.1575
    ],
    "min_ms": 83.396,
    "max_ms": 89.33,
    "spread": 1.0711544918221498
  }
]
````

## 1024-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
1024,0,1990003000,236516000,2226519000
1024,1,1996694000,232425000,2229119000
1024,2,1977157000,241875000,2219032000
1024,3,2022933000,232796000,2255729000

````

## 1024-0-baseline.stats

````text
        8.95 real         8.90 user         0.02 sys
            32768000  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                2966  page reclaims
                  10  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                2509  involuntary context switches
        217716804361  instructions retired
         38777708774  cycles elapsed
            28623256  peak memory footprint

````

## 1024-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,1024,0,91452417
html.parser,1024,1,40989875
html.parser,1024,2,40246166
html.parser,1024,3,40317875

````

## 1024-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,1024,0,128792584
html5lib,1024,1,85589792
html5lib,1024,2,85437333
html5lib,1024,3,84974000

````

## 1024-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,1024,0,80951125
lxml,1024,1,35303667
lxml,1024,2,35023750
lxml,1024,3,34685458

````

## 1024-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,1024,0,14814792
parsel/lxml,1024,1,14169750
parsel/lxml,1024,2,14149750
parsel/lxml,1024,3,14209916

````

## 1024-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
1024,0,1410166000,217215000,1627381000
1024,1,1366229000,213023000,1579252000
1024,2,1376199000,213260000,1589459000
1024,3,1397551000,226056000,1623607000

````

## 1024-1-candidate.stats

````text
        6.44 real         6.39 user         0.01 sys
            32407552  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                2822  page reclaims
                  10  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   3  voluntary context switches
                2807  involuntary context switches
        153659444685  instructions retired
         27875995848  cycles elapsed
            27787672  peak memory footprint

````

## 1024-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,1024,0,90390541
html.parser,1024,1,43227584
html.parser,1024,2,41929917
html.parser,1024,3,42291708

````

## 1024-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,1024,0,127333000
html5lib,1024,1,84888083
html5lib,1024,2,84168125
html5lib,1024,3,83975125

````

## 1024-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,1024,0,77023167
lxml,1024,1,34884083
lxml,1024,2,34953708
lxml,1024,3,34697875

````

## 1024-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,1024,0,14605625
parsel/lxml,1024,1,14186333
parsel/lxml,1024,2,14122208
parsel/lxml,1024,3,14033792

````

## 1024-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
1024,0,1382091000,223873000,1605964000
1024,1,1404490000,204527000,1609017000
1024,2,1337244000,209275000,1546519000
1024,3,1423466000,221490000,1644956000

````

## 1024-2-candidate.stats

````text
        6.43 real         6.40 user         0.01 sys
            32047104  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                2989  page reclaims
                  10  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                 951  involuntary context switches
        153647472689  instructions retired
         27882292543  cycles elapsed
            27574680  peak memory footprint

````

## 1024-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
1024,0,1942399000,232655000,2175054000
1024,1,2004077000,249080000,2253157000
1024,2,1975924000,238895000,2214819000
1024,3,1937329000,253888000,2191217000

````

## 1024-3-baseline.stats

````text
        8.86 real         8.81 user         0.02 sys
            32669696  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                2856  page reclaims
                  10  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   3  voluntary context switches
                1854  involuntary context switches
        217925646850  instructions retired
         38325589887  cycles elapsed
            28148120  peak memory footprint

````

## 128-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
128,0,221721000,27636000,249357000
128,1,217465000,28903000,246368000
128,2,213332000,28159000,241491000
128,3,221747000,28029000,249776000

````

## 128-0-baseline.stats

````text
        1.00 real         0.99 user         0.00 sys
            18038784  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1603  page reclaims
                   9  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   1  voluntary context switches
                 116  involuntary context switches
         25328373219  instructions retired
          4345730092  cycles elapsed
            13353320  peak memory footprint

````

## 128-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,128,0,52516416
html.parser,128,1,5406000
html.parser,128,2,5152500
html.parser,128,3,5488750

````

## 128-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,128,0,53542291
html5lib,128,1,10705875
html5lib,128,2,10783292
html5lib,128,3,10654708

````

## 128-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,128,0,53258417
lxml,128,1,4376709
lxml,128,2,4404875
lxml,128,3,4491541

````

## 128-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,128,0,2690250
parsel/lxml,128,1,1788250
parsel/lxml,128,2,1766292
parsel/lxml,128,3,1745500

````

## 128-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
128,0,168388000,28448000,196836000
128,1,171693000,26188000,197881000
128,2,160866000,26740000,187606000
128,3,184036000,26805000,210841000

````

## 128-1-candidate.stats

````text
        0.80 real         0.79 user         0.00 sys
            18415616  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1628  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   1  voluntary context switches
                 238  involuntary context switches
         18731264949  instructions retired
          3455760159  cycles elapsed
            13746560  peak memory footprint

````

## 128-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,128,0,52092166
html.parser,128,1,5109166
html.parser,128,2,5130916
html.parser,128,3,5105333

````

## 128-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,128,0,52480041
html5lib,128,1,10411000
html5lib,128,2,10574625
html5lib,128,3,10546292

````

## 128-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,128,0,45935875
lxml,128,1,4556166
lxml,128,2,4408209
lxml,128,3,4419167

````

## 128-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,128,0,1966333
parsel/lxml,128,1,1752875
parsel/lxml,128,2,1782000
parsel/lxml,128,3,1755708

````

## 128-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
128,0,167955000,26750000,194705000
128,1,164822000,26641000,191463000
128,2,163427000,26348000,189775000
128,3,163513000,26715000,190228000

````

## 128-2-candidate.stats

````text
        0.78 real         0.77 user         0.00 sys
            18022400  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1604  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                  83  involuntary context switches
         18655481923  instructions retired
          3420677958  cycles elapsed
            13336936  peak memory footprint

````

## 128-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
128,0,238185000,31649000,269834000
128,1,231743000,30136000,261879000
128,2,235290000,31778000,267068000
128,3,229074000,28719000,257793000

````

## 128-3-baseline.stats

````text
        1.07 real         1.06 user         0.00 sys
            18382848  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1626  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 131  involuntary context switches
         25324580780  instructions retired
          4623475605  cycles elapsed
            13713792  peak memory footprint

````

## 512-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
512,0,959706000,120061000,1079767000
512,1,1003185000,125257000,1128442000
512,2,977014000,121089000,1098103000
512,3,961532000,113877000,1075409000

````

## 512-0-baseline.stats

````text
        4.40 real         4.37 user         0.01 sys
            24690688  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                2011  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                1128  involuntary context switches
        107635691365  instructions retired
         19037628738  cycles elapsed
            19874176  peak memory footprint

````

## 512-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,512,0,66636208
html.parser,512,1,20210417
html.parser,512,2,20285958
html.parser,512,3,20088791

````

## 512-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,512,0,84744583
html5lib,512,1,42511417
html5lib,512,2,42326375
html5lib,512,3,42293500

````

## 512-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,512,0,61210500
lxml,512,1,17579833
lxml,512,2,17519167
lxml,512,3,17401917

````

## 512-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,512,0,8298167
parsel/lxml,512,1,7196791
parsel/lxml,512,2,7293000
parsel/lxml,512,3,7243042

````

## 512-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
512,0,693139000,104056000,797195000
512,1,684648000,108047000,792695000
512,2,678217000,106263000,784480000
512,3,705611000,113250000,818861000

````

## 512-1-candidate.stats

````text
        3.21 real         3.19 user         0.00 sys
            24477696  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1993  page reclaims
                  10  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 607  involuntary context switches
         76512225513  instructions retired
         13896096540  cycles elapsed
            19759512  peak memory footprint

````

## 512-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,512,0,67562167
html.parser,512,1,24435791
html.parser,512,2,25735666
html.parser,512,3,21501625

````

## 512-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,512,0,84850875
html5lib,512,1,42817500
html5lib,512,2,44277750
html5lib,512,3,47133583

````

## 512-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,512,0,59282958
lxml,512,1,17678500
lxml,512,2,17397000
lxml,512,3,17486250

````

## 512-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,512,0,7523875
parsel/lxml,512,1,7153208
parsel/lxml,512,2,7231458
parsel/lxml,512,3,7084583

````

## 512-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
512,0,686410000,106277000,792687000
512,1,670082000,104606000,774688000
512,2,677742000,121511000,799253000
512,3,675554000,104410000,779964000

````

## 512-2-candidate.stats

````text
        3.16 real         3.14 user         0.01 sys
            24510464  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1999  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 984  involuntary context switches
         76218146116  instructions retired
         13705346673  cycles elapsed
            19775872  peak memory footprint

````

## 512-2-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,512,0,69127792
html.parser,512,1,20967709
html.parser,512,2,20669959
html.parser,512,3,20971416

````

## 512-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
512,0,992791000,125955000,1118746000
512,1,1050945000,121338000,1172283000
512,2,989080000,117743000,1106823000
512,3,1000774000,116705000,1117479000

````

## 512-3-baseline.stats

````text
        4.53 real         4.48 user         0.02 sys
            24870912  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                2326  page reclaims
                  10  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                4117  involuntary context switches
        107224148057  instructions retired
         19454459809  cycles elapsed
            20218264  peak memory footprint

````

## 512-3-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,512,0,69692250
html.parser,512,1,20353750
html.parser,512,2,20304083
html.parser,512,3,19802708

````

## long-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
long,0,1673998000,29174000,1703172000
long,1,1742237000,29392000,1771629000
long,2,1741423000,30082000,1771505000
long,3,1706740000,29703000,1736443000

````

## long-0-baseline.stats

````text
        7.01 real         6.97 user         0.01 sys
            18726912  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1646  page reclaims
                   6  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   3  voluntary context switches
                2041  involuntary context switches
        182789052231  instructions retired
         30404864985  cycles elapsed
            13959552  peak memory footprint

````

## long-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,long,0,52336292
html.parser,long,1,5576000
html.parser,long,2,5489500
html.parser,long,3,5542834

````

## long-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,long,0,56283209
html5lib,long,1,13995875
html5lib,long,2,14111333
html5lib,long,3,14064083

````

## long-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,long,0,47180291
lxml,long,1,4605375
lxml,long,2,4667292
lxml,long,3,4603917

````

## long-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,long,0,2677667
parsel/lxml,long,1,1982083
parsel/lxml,long,2,1887500
parsel/lxml,long,3,1948291

````

## long-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
long,0,451322000,28424000,479746000
long,1,424462000,26636000,451098000
long,2,414427000,26104000,440531000
long,3,416292000,28352000,444644000

````

## long-1-candidate.stats

````text
        1.85 real         1.83 user         0.00 sys
            18710528  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1641  page reclaims
                  10  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                 297  involuntary context switches
         46844749223  instructions retired
          8007520922  cycles elapsed
            14008704  peak memory footprint

````

## long-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,long,0,53273291
html.parser,long,1,5552292
html.parser,long,2,5491208
html.parser,long,3,5503542

````

## long-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,long,0,56173167
html5lib,long,1,14027667
html5lib,long,2,14132792
html5lib,long,3,13959959

````

## long-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,long,0,46233834
lxml,long,1,4614958
lxml,long,2,4465125
lxml,long,3,4735708

````

## long-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,long,0,2189125
parsel/lxml,long,1,1900875
parsel/lxml,long,2,1881833
parsel/lxml,long,3,1954250

````

## long-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
long,0,423138000,26470000,449608000
long,1,415787000,25945000,441732000
long,2,415856000,26854000,442710000
long,3,419584000,26559000,446143000

````

## long-2-candidate.stats

````text
        1.81 real         1.80 user         0.00 sys
            18628608  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1640  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 189  involuntary context switches
         46608260296  instructions retired
          7913196203  cycles elapsed
            13943144  peak memory footprint

````

## long-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
long,0,1721839000,31566000,1753405000
long,1,1726216000,29749000,1755965000
long,2,1729188000,29143000,1758331000
long,3,1705424000,34476000,1739900000

````

## long-3-baseline.stats

````text
        7.04 real         6.99 user         0.02 sys
            18776064  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1650  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                2353  involuntary context switches
        182805635645  instructions retired
         30434984964  cycles elapsed
            14041472  peak memory footprint

````

## python-appetite-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-appetite,0,276122000,1861000,277983000
python-appetite,1,269647000,1797000,271444000
python-appetite,2,281158000,1840000,282998000
python-appetite,3,278203000,1888000,280091000

````

## python-appetite-0-baseline.stats

````text
        1.12 real         1.11 user         0.00 sys
            17678336  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1582  page reclaims
                   6  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   6  voluntary context switches
                 203  involuntary context switches
         27232847583  instructions retired
          4847276698  cycles elapsed
            13009280  peak memory footprint

````

## python-appetite-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,python-appetite,0,59234875
html.parser,python-appetite,1,2782000
html.parser,python-appetite,2,2947542
html.parser,python-appetite,3,2744000

````

## python-appetite-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,python-appetite,0,49988375
html5lib,python-appetite,1,4454667
html5lib,python-appetite,2,5500209
html5lib,python-appetite,3,4301834

````

## python-appetite-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,python-appetite,0,45511500
lxml,python-appetite,1,1854542
lxml,python-appetite,2,1638584
lxml,python-appetite,3,1522334

````

## python-appetite-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-appetite,0,2836500
parsel/lxml,python-appetite,1,409208
parsel/lxml,python-appetite,2,251666
parsel/lxml,python-appetite,3,227833

````

## python-appetite-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-appetite,0,119631000,1541000,121172000
python-appetite,1,116004000,1609000,117613000
python-appetite,2,115637000,1704000,117341000
python-appetite,3,117841000,1618000,119459000

````

## python-appetite-1-candidate.stats

````text
        0.49 real         0.48 user         0.00 sys
            17448960  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1573  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                  78  involuntary context switches
         11918661388  instructions retired
          2119866956  cycles elapsed
            12763496  peak memory footprint

````

## python-appetite-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,python-appetite,0,48799750
html.parser,python-appetite,1,1889833
html.parser,python-appetite,2,1829208
html.parser,python-appetite,3,1850458

````

## python-appetite-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,python-appetite,0,46860875
html5lib,python-appetite,1,4168667
html5lib,python-appetite,2,4002667
html5lib,python-appetite,3,4095333

````

## python-appetite-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,python-appetite,0,43382000
lxml,python-appetite,1,1485250
lxml,python-appetite,2,1452917
lxml,python-appetite,3,1452458

````

## python-appetite-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-appetite,0,490125
parsel/lxml,python-appetite,1,265750
parsel/lxml,python-appetite,2,231625
parsel/lxml,python-appetite,3,208250

````

## python-appetite-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-appetite,0,128031000,1763000,129794000
python-appetite,1,125508000,1616000,127124000
python-appetite,2,123571000,1549000,125120000
python-appetite,3,121398000,1688000,123086000

````

## python-appetite-2-candidate.stats

````text
        0.51 real         0.51 user         0.00 sys
            17317888  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1561  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                  56  involuntary context switches
         11955562577  instructions retired
          2272124541  cycles elapsed
            12632424  peak memory footprint

````

## python-appetite-2-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,python-appetite,0,55489250
html.parser,python-appetite,1,2099875
html.parser,python-appetite,2,1930125
html.parser,python-appetite,3,1896458

````

## python-appetite-2-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,python-appetite,0,48460666
html5lib,python-appetite,1,4410292
html5lib,python-appetite,2,4305000
html5lib,python-appetite,3,4480416

````

## python-appetite-2-lxml.csv

````text
backend,case,sample,total_ns
lxml,python-appetite,0,47411833
lxml,python-appetite,1,1525750
lxml,python-appetite,2,1426041
lxml,python-appetite,3,1431459

````

## python-appetite-2-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-appetite,0,2295416
parsel/lxml,python-appetite,1,213125
parsel/lxml,python-appetite,2,172458
parsel/lxml,python-appetite,3,156250

````

## python-appetite-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-appetite,0,278560000,1944000,280504000
python-appetite,1,262398000,1794000,264192000
python-appetite,2,265278000,1786000,267064000
python-appetite,3,302794000,1973000,304767000

````

## python-appetite-3-baseline.stats

````text
        1.13 real         1.10 user         0.01 sys
            17432576  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1567  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                1796  involuntary context switches
         27334689722  instructions retired
          4829737164  cycles elapsed
            12747112  peak memory footprint

````

## python-appetite-3-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,python-appetite,0,49026333
html.parser,python-appetite,1,1933042
html.parser,python-appetite,2,1817959
html.parser,python-appetite,3,1830000

````

## python-appetite-3-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,python-appetite,0,46447125
html5lib,python-appetite,1,4022709
html5lib,python-appetite,2,4021834
html5lib,python-appetite,3,3950292

````

## python-appetite-3-lxml.csv

````text
backend,case,sample,total_ns
lxml,python-appetite,0,42455667
lxml,python-appetite,1,1409166
lxml,python-appetite,2,1382541
lxml,python-appetite,3,1416375

````

## python-appetite-3-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-appetite,0,390708
parsel/lxml,python-appetite,1,208459
parsel/lxml,python-appetite,2,171500
parsel/lxml,python-appetite,3,226667

````

## python-interpreter-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-interpreter,0,431762000,2002000,433764000
python-interpreter,1,427339000,2186000,429525000
python-interpreter,2,432792000,1948000,434740000
python-interpreter,3,416450000,1884000,418334000

````

## python-interpreter-0-baseline.stats

````text
        1.73 real         1.71 user         0.00 sys
            18857984  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1654  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                 297  involuntary context switches
         43673125211  instructions retired
          7454440058  cycles elapsed
            14156160  peak memory footprint

````

## python-interpreter-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,python-interpreter,0,53456667
html.parser,python-interpreter,1,3880625
html.parser,python-interpreter,2,3540708
html.parser,python-interpreter,3,3531208

````

## python-interpreter-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,python-interpreter,0,49679500
html5lib,python-interpreter,1,7494709
html5lib,python-interpreter,2,7506833
html5lib,python-interpreter,3,7419083

````

## python-interpreter-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,python-interpreter,0,44332000
lxml,python-interpreter,1,2786625
lxml,python-interpreter,2,2742125
lxml,python-interpreter,3,2725500

````

## python-interpreter-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-interpreter,0,491833
parsel/lxml,python-interpreter,1,295042
parsel/lxml,python-interpreter,2,346291
parsel/lxml,python-interpreter,3,297500

````

## python-interpreter-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-interpreter,0,246176000,1878000,248054000
python-interpreter,1,224866000,1616000,226482000
python-interpreter,2,219247000,1617000,220864000
python-interpreter,3,217609000,1720000,219329000

````

## python-interpreter-1-candidate.stats

````text
        0.92 real         0.91 user         0.00 sys
            19054592  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1646  page reclaims
                  25  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   3  voluntary context switches
                 182  involuntary context switches
         22626636396  instructions retired
          4010039441  cycles elapsed
            14385536  peak memory footprint

````

## python-interpreter-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,python-interpreter,0,49996875
html.parser,python-interpreter,1,3435125
html.parser,python-interpreter,2,3299667
html.parser,python-interpreter,3,3386291

````

## python-interpreter-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,python-interpreter,0,49694416
html5lib,python-interpreter,1,7508459
html5lib,python-interpreter,2,7406125
html5lib,python-interpreter,3,7415541

````

## python-interpreter-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,python-interpreter,0,44252250
lxml,python-interpreter,1,2746583
lxml,python-interpreter,2,2718541
lxml,python-interpreter,3,2668541

````

## python-interpreter-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-interpreter,0,523709
parsel/lxml,python-interpreter,1,310583
parsel/lxml,python-interpreter,2,287334
parsel/lxml,python-interpreter,3,281416

````

## python-interpreter-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-interpreter,0,222341000,1620000,223961000
python-interpreter,1,219341000,1619000,220960000
python-interpreter,2,233188000,1798000,234986000
python-interpreter,3,218558000,1593000,220151000

````

## python-interpreter-2-candidate.stats

````text
        0.91 real         0.90 user         0.00 sys
            18710528  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1645  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 142  involuntary context switches
         22676269509  instructions retired
          3948984704  cycles elapsed
            14025064  peak memory footprint

````

## python-interpreter-2-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-interpreter,0,523583
parsel/lxml,python-interpreter,1,291916
parsel/lxml,python-interpreter,2,268000
parsel/lxml,python-interpreter,3,339125

````

## python-interpreter-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
python-interpreter,0,461489000,2047000,463536000
python-interpreter,1,454588000,1900000,456488000
python-interpreter,2,415822000,1838000,417660000
python-interpreter,3,427064000,1916000,428980000

````

## python-interpreter-3-baseline.stats

````text
        1.78 real         1.76 user         0.00 sys
            18857984  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1656  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 451  involuntary context switches
         43678793569  instructions retired
          7721585392  cycles elapsed
            14139752  peak memory footprint

````

## python-interpreter-3-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,python-interpreter,0,516333
parsel/lxml,python-interpreter,1,342542
parsel/lxml,python-interpreter,2,280458
parsel/lxml,python-interpreter,3,266083

````

## rfc2606-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,142510000,1401000,143911000
rfc2606,1,147659000,1881000,149540000
rfc2606,2,141132000,1393000,142525000
rfc2606,3,143357000,1303000,144660000

````

## rfc2606-0-baseline.stats

````text
        0.59 real         0.58 user         0.00 sys
            16482304  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1510  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   1  voluntary context switches
                 212  involuntary context switches
         14860766922  instructions retired
          2558847138  cycles elapsed
            11796840  peak memory footprint

````

## rfc2606-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,rfc2606,0,48851833
html.parser,rfc2606,1,661875
html.parser,rfc2606,2,557917
html.parser,rfc2606,3,607209

````

## rfc2606-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,rfc2606,0,43565875
html5lib,rfc2606,1,1497667
html5lib,rfc2606,2,1369125
html5lib,rfc2606,3,1358625

````

## rfc2606-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,rfc2606,0,42152084
lxml,rfc2606,1,524541
lxml,rfc2606,2,456042
lxml,rfc2606,3,464834

````

## rfc2606-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,rfc2606,0,255041
parsel/lxml,rfc2606,1,103917
parsel/lxml,rfc2606,2,85083
parsel/lxml,rfc2606,3,115500

````

## rfc2606-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,48157000,1175000,49332000
rfc2606,1,47816000,1079000,48895000
rfc2606,2,47711000,1061000,48772000
rfc2606,3,47504000,1108000,48612000

````

## rfc2606-1-candidate.stats

````text
        0.20 real         0.20 user         0.00 sys
            16400384  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1501  page reclaims
                   9  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                  26  involuntary context switches
          5156304896  instructions retired
           906475650  cycles elapsed
            11714920  peak memory footprint

````

## rfc2606-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,rfc2606,0,47173458
html.parser,rfc2606,1,570458
html.parser,rfc2606,2,529125
html.parser,rfc2606,3,548041

````

## rfc2606-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,rfc2606,0,43600791
html5lib,rfc2606,1,1297875
html5lib,rfc2606,2,1309417
html5lib,rfc2606,3,1337375

````

## rfc2606-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,rfc2606,0,41775375
lxml,rfc2606,1,541125
lxml,rfc2606,2,465500
lxml,rfc2606,3,443667

````

## rfc2606-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,rfc2606,0,258916
parsel/lxml,rfc2606,1,135375
parsel/lxml,rfc2606,2,94791
parsel/lxml,rfc2606,3,79209

````

## rfc2606-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,52159000,1252000,53411000
rfc2606,1,48950000,1156000,50106000
rfc2606,2,48762000,1156000,49918000
rfc2606,3,49016000,1030000,50046000

````

## rfc2606-2-candidate.stats

````text
        0.21 real         0.21 user         0.00 sys
            16302080  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1499  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                  28  involuntary context switches
          5154534063  instructions retired
           941992385  cycles elapsed
            11616616  peak memory footprint

````

## rfc2606-2-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,rfc2606,0,46118833
html.parser,rfc2606,1,566209
html.parser,rfc2606,2,512209
html.parser,rfc2606,3,588708

````

## rfc2606-2-lxml.csv

````text
backend,case,sample,total_ns
lxml,rfc2606,0,47695209
lxml,rfc2606,1,573584
lxml,rfc2606,2,478375
lxml,rfc2606,3,458208

````

## rfc2606-2-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,rfc2606,0,268917
parsel/lxml,rfc2606,1,138166
parsel/lxml,rfc2606,2,93917
parsel/lxml,rfc2606,3,88250

````

## rfc2606-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,150346000,1564000,151910000
rfc2606,1,149566000,1365000,150931000
rfc2606,2,145352000,1334000,146686000
rfc2606,3,174444000,2113000,176557000

````

## rfc2606-3-baseline.stats

````text
        0.63 real         0.62 user         0.00 sys
            16318464  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1499  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 582  involuntary context switches
         14883112722  instructions retired
          2747529176  cycles elapsed
            11633000  peak memory footprint

````

## rfc2606-3-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,rfc2606,0,45930375
html.parser,rfc2606,1,575875
html.parser,rfc2606,2,517792
html.parser,rfc2606,3,514875

````

## rfc2606-3-lxml.csv

````text
backend,case,sample,total_ns
lxml,rfc2606,0,41378833
lxml,rfc2606,1,491042
lxml,rfc2606,2,439667
lxml,rfc2606,3,503125

````

## rfc2606-3-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,rfc2606,0,281541
parsel/lxml,rfc2606,1,137500
parsel/lxml,rfc2606,2,92292
parsel/lxml,rfc2606,3,82292

````

## rfc2606-4-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,146915000,1389000,148304000
rfc2606,1,136555000,1236000,137791000
rfc2606,2,131329000,1243000,132572000
rfc2606,3,130924000,1200000,132124000

````

## rfc2606-4-baseline.stats

````text
        0.56 real         0.55 user         0.00 sys
            16531456  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1485  page reclaims
                  32  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                 115  involuntary context switches
         14854142189  instructions retired
          2475309751  cycles elapsed
            11845992  peak memory footprint

````

## rfc2606-5-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,50798000,1196000,51994000
rfc2606,1,48801000,1161000,49962000
rfc2606,2,49083000,1059000,50142000
rfc2606,3,49860000,1126000,50986000

````

## rfc2606-5-candidate.stats

````text
        0.21 real         0.21 user         0.00 sys
            16482304  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1509  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   3  voluntary context switches
                  27  involuntary context switches
          5151066323  instructions retired
           978386197  cycles elapsed
            11796840  peak memory footprint

````

## rfc2606-6-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,52262000,1194000,53456000
rfc2606,1,53166000,1324000,54490000
rfc2606,2,57772000,1262000,59034000
rfc2606,3,54355000,1447000,55802000

````

## rfc2606-6-candidate.stats

````text
        0.23 real         0.22 user         0.00 sys
            16646144  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1520  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 171  involuntary context switches
          5157312022  instructions retired
          1016305006  cycles elapsed
            11977088  peak memory footprint

````

## rfc2606-7-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
rfc2606,0,144294000,1363000,145657000
rfc2606,1,141195000,1367000,142562000
rfc2606,2,143017000,1220000,144237000
rfc2606,3,133275000,1229000,134504000

````

## rfc2606-7-baseline.stats

````text
        0.58 real         0.57 user         0.00 sys
            16351232  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1477  page reclaims
                  29  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   3  voluntary context switches
                 127  involuntary context switches
         14868761569  instructions retired
          2525246424  cycles elapsed
            11665768  peak memory footprint

````

## w3c-uri-0-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
w3c-uri,0,266148000,1473000,267621000
w3c-uri,1,264688000,1445000,266133000
w3c-uri,2,267713000,1456000,269169000
w3c-uri,3,263320000,1512000,264832000

````

## w3c-uri-0-baseline.stats

````text
        1.08 real         1.07 user         0.00 sys
            17039360  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1543  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   2  voluntary context switches
                 111  involuntary context switches
         28222618366  instructions retired
          4720200233  cycles elapsed
            12370304  peak memory footprint

````

## w3c-uri-0-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,w3c-uri,0,42724292
html.parser,w3c-uri,1,1091083
html.parser,w3c-uri,2,1038625
html.parser,w3c-uri,3,1031083

````

## w3c-uri-0-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,w3c-uri,0,44342000
html5lib,w3c-uri,1,2429625
html5lib,w3c-uri,2,2424334
html5lib,w3c-uri,3,2395958

````

## w3c-uri-0-lxml.csv

````text
backend,case,sample,total_ns
lxml,w3c-uri,0,42569083
lxml,w3c-uri,1,923625
lxml,w3c-uri,2,857166
lxml,w3c-uri,3,808583

````

## w3c-uri-0-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,w3c-uri,0,511375
parsel/lxml,w3c-uri,1,192541
parsel/lxml,w3c-uri,2,149584
parsel/lxml,w3c-uri,3,122167

````

## w3c-uri-1-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
w3c-uri,0,89176000,1348000,90524000
w3c-uri,1,85182000,1324000,86506000
w3c-uri,2,87902000,1428000,89330000
w3c-uri,3,85782000,1281000,87063000

````

## w3c-uri-1-candidate.stats

````text
        0.36 real         0.36 user         0.00 sys
            16809984  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1509  page reclaims
                  25  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   3  voluntary context switches
                  52  involuntary context switches
          8755758085  instructions retired
          1563980379  cycles elapsed
            12124520  peak memory footprint

````

## w3c-uri-1-html.parser.csv

````text
backend,case,sample,total_ns
html.parser,w3c-uri,0,42560292
html.parser,w3c-uri,1,1162417
html.parser,w3c-uri,2,1012417
html.parser,w3c-uri,3,1020042

````

## w3c-uri-1-html5lib.csv

````text
backend,case,sample,total_ns
html5lib,w3c-uri,0,45314833
html5lib,w3c-uri,1,2489500
html5lib,w3c-uri,2,2401792
html5lib,w3c-uri,3,2381958

````

## w3c-uri-1-lxml.csv

````text
backend,case,sample,total_ns
lxml,w3c-uri,0,42638375
lxml,w3c-uri,1,822000
lxml,w3c-uri,2,801250
lxml,w3c-uri,3,834875

````

## w3c-uri-1-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,w3c-uri,0,359583
parsel/lxml,w3c-uri,1,166000
parsel/lxml,w3c-uri,2,118167
parsel/lxml,w3c-uri,3,113833

````

## w3c-uri-2-candidate.csv

````text
case,sample,parse_ns,query_ns,total_ns
w3c-uri,0,83683000,1258000,84941000
w3c-uri,1,82560000,1249000,83809000
w3c-uri,2,82136000,1260000,83396000
w3c-uri,3,82364000,1372000,83736000

````

## w3c-uri-2-candidate.stats

````text
        0.34 real         0.34 user         0.00 sys
            16957440  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1539  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                  37  involuntary context switches
          8754028246  instructions retired
          1515280439  cycles elapsed
            12271976  peak memory footprint

````

## w3c-uri-2-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,w3c-uri,0,297750
parsel/lxml,w3c-uri,1,127708
parsel/lxml,w3c-uri,2,96667
parsel/lxml,w3c-uri,3,86959

````

## w3c-uri-3-baseline.csv

````text
case,sample,parse_ns,query_ns,total_ns
w3c-uri,0,284895000,1487000,286382000
w3c-uri,1,275698000,1466000,277164000
w3c-uri,2,280921000,1687000,282608000
w3c-uri,3,278460000,1399000,279859000

````

## w3c-uri-3-baseline.stats

````text
        1.13 real         1.12 user         0.00 sys
            16924672  maximum resident set size
                   0  average shared memory size
                   0  average unshared data size
                   0  average unshared stack size
                1537  page reclaims
                   5  page faults
                   0  swaps
                   0  block input operations
                   0  block output operations
                   0  messages sent
                   0  messages received
                   0  signals received
                   0  voluntary context switches
                 277  involuntary context switches
         28251696871  instructions retired
          4926789063  cycles elapsed
            12239208  peak memory footprint

````

## w3c-uri-3-parsel-lxml.csv

````text
backend,case,sample,total_ns
parsel/lxml,w3c-uri,0,283292
parsel/lxml,w3c-uri,1,155583
parsel/lxml,w3c-uri,2,108334
parsel/lxml,w3c-uri,3,94666

````
