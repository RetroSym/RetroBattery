#!/bin/sh
# Packs native/out/retrobattery.exe into dist/RetroBattery-<version>.sis.
# Installs to C: so the startup list starts it at every boot.
set -e
cd "$(dirname "$0")"
VERSION=0.1.2
UID_APP=0xE7A3D503
TOOLS=../retrosend/tools
PY=$TOOLS/mamba/py27/bin/python2
ENS=$TOOLS/ensymble/src/ensymble.py
[ -f native/out/retrobattery.exe ] || { echo "run native/build.sh first"; exit 1; }

mkdir -p cert dist
if [ ! -f cert/retrobattery_key.pem ]; then
  openssl req -x509 -newkey rsa:1024 -sha1 -nodes \
    -not_before 20080101000000Z -not_after 20371231000000Z \
    -subj "/CN=RetroBattery/O=RetroBattery" \
    -keyout cert/retrobattery_key.pem -out cert/retrobattery_cert.pem
  openssl rsa -in cert/retrobattery_key.pem -traditional -out cert/retrobattery_key.pem
fi

rm -rf build && mkdir -p build/sis/sys/bin build/sis/private/101f875a/import
cp native/out/retrobattery.exe build/sis/sys/bin/
mkdir -p build/sis/private/10003a3f/import/apps
cp native/out/retrobattery_reg.rsc build/sis/private/10003a3f/import/apps/
"$PY" ../symbiolink/scripts/make_startup_rsc.py "$ENS" '\sys\bin\retrobattery.exe' \
  "build/sis/private/101f875a/import/[e7a3d503].rsc"
"$PY" "$ENS" simplesis --uid=$UID_APP --version=$VERSION --drive=C \
  --caption="RetroBattery" --vendor="RetroBattery" \
  --cert=cert/retrobattery_cert.pem --privkey=cert/retrobattery_key.pem \
  build/sis dist/RetroBattery-$VERSION.sis </dev/null
ls -la dist
