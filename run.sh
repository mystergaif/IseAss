#!/bin/bash
# run.sh - Run Assault Cube with the ESP cheat
GAME_DIR="/home/myster_gaif/Documents/Reverse_Enginering/game/AssaultCubev/AssaultCube1.3.0.2"
CHEAT_SO="/home/myster_gaif/Documents/Reverse_Enginering/game/AssaultCubev/IseAss/libcheat.so"

if [ ! -f "$CHEAT_SO" ]; then
    echo "Cheat library not found! Run 'make' first."
    exit 1
fi

export SDL_VIDEODRIVER=x11
export LD_PRELOAD="$CHEAT_SO"

cd "$GAME_DIR" || exit 1
./assaultcube.sh "$@"
