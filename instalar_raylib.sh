#!/usr/bin/env bash
# Instala a raylib 5.5 no Ubuntu/WSL para compilar a versão com janela (make gui).
# Precisa rodar só uma vez. Vai pedir a senha do sudo.
set -e

sudo apt update
sudo apt install -y build-essential git libasound2-dev libx11-dev libxrandr-dev libxi-dev \
    libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev

PASTA=/tmp/raylib-fishz
if [ ! -d "$PASTA" ]; then
    git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git "$PASTA"
fi

cd "$PASTA/src"
make PLATFORM=PLATFORM_DESKTOP -j"$(nproc)"
sudo make install

echo
echo "raylib instalada! Agora, na pasta do projeto: make run-gui"
