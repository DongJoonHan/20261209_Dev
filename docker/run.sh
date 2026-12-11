#!/bin/sh
# Run a command inside the claudecodeclang image with the project mounted at /work.
#   docker/run.sh cmake --preset unit
#   docker/run.sh versions
# pwd -W gives a Windows path under Git Bash; plain pwd elsewhere
root="$(cd "$(dirname "$0")/.." && (pwd -W 2>/dev/null || pwd))"
MSYS_NO_PATHCONV=1 exec docker run --rm -v "${root}:/work" -w /work claudecodeclang "$@"
