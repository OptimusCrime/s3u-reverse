#!/bin/bash
# Menus, pictures and network games on Linux in WSL, on screens of their own: no game lock, nothing on the user's
# screen, several at once (docs/tools/runtime_checks.md). From Windows, in the checkout or a worktree:
#   MSYS_NO_PATHCONV=1 wsl -d Ubuntu -u dev -- bash tools/wsl_checks.sh build
#   MSYS_NO_PATHCONV=1 wsl -d Ubuntu -u dev -- bash tools/wsl_checks.sh all                    # about 20 minutes
#   ... wsl_checks.sh GROUP menus [SCRIPT,SCRIPT...]        ... wsl_checks.sh GROUP multiplayer [options]
#   ... wsl_checks.sh GROUP screens [SET...]                (a GROUP: any name; a copy of the program and a log of its own)
# Logs: build/wsl-GROUP.txt. The texts in the pictures are a Swedish PC's (docs/portable_plan.md, "Language").
# Three players through the relay: build the server for Linux first, on Windows: python tools/s3lobby.py, then
#   ... wsl_checks.sh relay3 multiplayer --players 3 --relay
# and our lobby server, encrypted (the same server):  ... wsl_checks.sh lobby s3lobby [--wrong-key | --without-key]
#   ... wsl_checks.sh lobby2 multiplayer --lobby --s3lobby
# (build takes 10 compilers at once, or as many as S3RE_JOBS says: wsl -d Ubuntu -u dev -- env S3RE_JOBS=4 bash ...)
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
name=$(basename "$root")
export S3RE_COPY=$HOME/s3re-$name
cd "$root" || exit 1
if [ "$1" = build ]; then
    exec bash tools/wsl_build.sh
fi
if [ "$1" = all ]; then
    run="bash tools/wsl_checks.sh"
    ($run m1 menus menus,campaign,tutorial,load-save,single-player,cancels,leftovers,input-single-player
     $run m2 menus campaign-end,tutorial-end,single-player-end,game-end
     $run mp multiplayer) &
    $run s1 screens screens resolutions panels-1 panels-2 panels-3 statistics-1 statistics-2 statistics-3 buildings-1 \
        buildings-2 buildings-3 units &
    $run s2 screens place-asian place-roman place-egyptian place-amazon &
    $run s3 screens spells-roman spells-egyptian spells-asian spells-amazon landscapes trade mission-1 mission-5 mission-12 \
        mission-23 mission-34 mission-41 mission-56 &
    $run s4 screens modifier-keys race-roman race-egyptian race-asian race-amazon units-roman units-egyptian units-asian \
        units-amazon &
    wait
    exit
fi
export LOCPATH=$HOME/locales TZ=Europe/Stockholm S3RE_GAME_DIR=$HOME/s3game
group=$1 kind=$2
shift 2
folder=$HOME/s3re-runs/$name/$group
program=$folder/bin/s3re
mkdir -p "$folder"
rsync -a --delete "$S3RE_COPY/build/linux/bin/" "$folder/bin/"
case $kind in
menus) command=(tools/check_menus.py --portable "$program" ${1:+--scripts "$1"}) ;;
screens) command=(tools/check_all_screens.py "--portable=$program" "$@") ;;
multiplayer) command=(tools/check_multiplayer.py --portable "$program" --no-record "$@") ;;
s3lobby) command=(tools/check_s3lobby.py --portable "$program" "$@") ;;
*) echo "menus, screens, multiplayer or s3lobby, not '$kind'"; exit 1 ;;
esac
LC_ALL=sv_SE.UTF-8 LANG=sv_SE.UTF-8 python3 "${command[@]}" > "build/wsl-$group.txt" 2>&1
echo "$group exit $?" | tee -a "build/wsl-$group.txt"
