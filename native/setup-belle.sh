#!/bin/sh
# Adds the Belle files RetroBattery needs to the S60 3rd FP2 SDK (EPOCROOT).
# Nokia's headers and libraries are not in this repo: this extracts them
# from Nokia_Symbian_Belle_SDK_v1.0.zip. Needs unzip and unshield.
#
#   sh native/setup-belle.sh /path/to/Nokia_Symbian_Belle_SDK_v1.0.zip
#
# Only adds files (epoc32/include/belle/, a few .dso in release/armv5/lib),
# never overwrites the FP2 SDK's own files.
set -e
ZIP=${1:?usage: setup-belle.sh Nokia_Symbian_Belle_SDK_v1.0.zip}
cd "$(dirname "$0")"
SDK=$(cd ../../symbian-sdk && pwd)
E=$SDK/s60_32/epoc32
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
unzip -oq "$ZIP" data1.cab data1.hdr data2.cab -d "$T"
(cd "$T" && unshield -d outer x data1.cab >/dev/null)
(cd "$T"/outer/SelfRegFiles2 && unshield -d sdk x data1.cab >/dev/null)
B="$T"/outer/SelfRegFiles2/sdk/CPP_API/epoc32
mkdir -p "$E/include/belle/mw"
cp "$B"/include/mw/hswidget.h "$B"/include/mw/hswidgetpublisher.h \
   "$B"/include/mw/hsdataobserver.h "$B"/include/mw/hsexception.h "$E/include/belle/mw/"
[ -d "$E/include/belle/stdapis" ] || cp -r "$B/include/stdapis" "$E/include/belle/stdapis"
for f in "$B"/release/armv5/lib/hswidgetpublisher*.dso "$B"/release/armv5/lib/libstdcpp.dso \
         "$B"/release/armv5/lib/libstdcpp\{*\}.dso; do
  n=$(basename "$f"); [ -e "$E/release/armv5/lib/$n" ] || cp "$f" "$E/release/armv5/lib/"
done
echo "Belle files added under $E"
