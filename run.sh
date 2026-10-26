#!/usr/bin/env bash

set -e
$(dirname $0)/compile.sh

if [[ "$OSTYPE" == "darwin"* ]]; then
    # Mac OSX
    /Applications/Mesen.app/Contents/MacOS/Mesen $(dirname $0)/frogger.nes
fi