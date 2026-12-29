#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
if [[ ! -e Config/DefaultEngine.ini ]]; then
 cp --no-clobber Config/DefaultEngine.ini.example Config/DefaultEngine.ini
fi
