#!/bin/bash

sudo apt install build-essential cmake git curl zip unzip tar pkg-config
git clone https://github.com/microsoft/vcpkg.git --depth=1 ~/.local/vcpkg
~/.local/vcpkg/bootstrap-vcpkg.sh -disableMetrics
export VCPKG_ROOT="$HOME/.local/vcpkg"

