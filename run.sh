#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [ -x "$HOME/.dotnet10/dotnet" ]; then export DOTNET_ROOT="$HOME/.dotnet10"; fi
exec ./build/game/YandereDemonia "$@"
