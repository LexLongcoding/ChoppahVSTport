#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
# Build Steinberg's VST3 validator (the SDK's own conformance tests; MIT licensed) into DIR, for checking the plugin:
#   plugin/tools/build_validator.sh DIR            -> DIR/vst3sdk/build/bin/Release/validator[.exe]
#   DIR/vst3sdk/build/bin/Release/validator build/plugin/bin/CHOPPAH.vst3
# Only the validator: the SDK's GUI samples (editorhost: GTK on Linux) are left out of the build.
set -euo pipefail
DIR="${1:?usage: build_validator.sh DIR}"
TAG="${VST3SDK_TAG:-v3.8.1_build_84}"
mkdir -p "$DIR"
cd "$DIR"
if [ ! -d vst3sdk ]; then
    git clone --depth 1 --branch "$TAG" https://github.com/steinbergmedia/vst3sdk.git
    git -C vst3sdk submodule update --init --depth 1 base pluginterfaces public.sdk cmake
fi
H=vst3sdk/public.sdk/samples/vst-hosting
rm -rf "$H/editorhost"
[ -f "$H/audiohost/CMakeLists.txt" ] && mv "$H/audiohost/CMakeLists.txt" "$H/audiohost/CMakeLists.txt.off"   # (its headers stay: the validator's tests read one)
cmake -S vst3sdk -B vst3sdk/build -DCMAKE_BUILD_TYPE=Release -DSMTG_ENABLE_VSTGUI_SUPPORT=OFF \
    -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF -DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=ON -DSMTG_RUN_VST_VALIDATOR=OFF
cmake --build vst3sdk/build --config Release --target validator -j 4
ls vst3sdk/build/bin/Release/
