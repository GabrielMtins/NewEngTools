#!/bin/sh

INSTALL_DIR="$HOME/bin"

rm -rf ./build

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j16

cp ./build/map2bmf/map2bmf "$INSTALL_DIR"
cp ./build/obj2mdl/obj2mdl "$INSTALL_DIR"
cp ./shader2embed/shader2embed.sh "$INSTALL_DIR"
