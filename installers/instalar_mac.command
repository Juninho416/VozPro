#!/bin/bash
cd "$(dirname "$0")"
DEST="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$DEST"
rm -rf "$DEST/VozPro.vst3"
cp -R VozPro.vst3 "$DEST/"
xattr -cr "$DEST/VozPro.vst3"
codesign --force --deep -s - "$DEST/VozPro.vst3"
echo
echo "VozPro instalado em $DEST"
echo "Abra sua DAW e faca um novo escaneamento de plugins."
