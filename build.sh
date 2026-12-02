#!/bin/sh
# Compile Rota et produit build/rota.vpk (nécessite le VitaSDK + vita2d installés).
set -e
: "${VITASDK:?Définis VITASDK, ex. export VITASDK=/usr/local/vitasdk}"
cmake -S . -B build
cmake --build build -j"$(nproc)"
echo "OK : build/rota.vpk"
