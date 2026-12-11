#!/bin/sh
# Builds retrobattery.exe (Nokia 808, Symbian Belle) into out/.
# Needs the Belle homescreen-publisher and Open C++ files added to the FP2 SDK
# (epoc32/include/belle/, hswidgetpublisher.dso, libstdcppv5.dso).
set -e
cd "$(dirname "$0")"
SDK=$(cd ../../symbian-sdk && pwd)
export EPOCROOT=$SDK/s60_32/
export PATH=$SDK/gnupoc-bin:$SDK/csl-gcc/bin:$PATH
cd group
bldmake bldfiles
abld build gcce urel
cd ..
mkdir -p out
cp "$EPOCROOT/epoc32/release/gcce/urel/retrobattery.exe" "$EPOCROOT/epoc32/data/z/private/10003a3f/apps/retrobattery_reg.rsc" out/
ls -la out
