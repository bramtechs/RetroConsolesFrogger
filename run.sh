#!/usr/bin/env bash

set -e
$(dirname $0)/compile.sh

if [[ "$OSTYPE" == "darwin"* ]]; then
    # Mac OSX
    /Applications/Mesen.app/Contents/MacOS/Mesen $(dirname $0)/out/frogger.nes

elif [[ "$OSTYPE" == "linux-gnu" ]]; then
    /usr/bin/Mesen $(dirname $0)/out/frogger.nes
fi
