#!/bin/sh
set -eu

image=${1:-miso:local}
version=${2:-dev}
bridge=ghcr.io/lichess-bot-devs/lichess-bot:2026.12.11.1-alpine@sha256:982a5e3c6a48f79e7c5506ddc79ed5653cfbd7b00841240696778bead3af06a7

# Exercise the default entrypoint and check move generation independently of search.
output=$(docker run --rm -i --network none "$image" <<'UCI'
uci
isready
ucinewgame
position startpos
go perft 3
quit
UCI
)
printf '%s\n' "$output"
for expected in uciok readyok 'Nodes searched: 8902'; do
    printf '%s\n' "$output" | grep -Fxq "$expected" || {
        echo "Missing engine response: $expected" >&2
        exit 1
    }
done

# Copy the executable as an init container would, then use the bridge's UCI client.
engines=$(mktemp -d)
trap 'rm -f "$engines/miso"; rmdir "$engines"' EXIT
chmod 711 "$engines"
docker run --rm --network none --user "$(id -u):$(id -g)" \
    -v "$engines:/engines" --entrypoint cp "$image" /usr/local/bin/miso /engines/miso

docker run --rm -i --network none --user 65532:65532 \
    -v "$engines:/engines:ro" --entrypoint python "$bridge" - "$version" <<'PY'
import sys

import chess.engine

board = chess.Board()
with chess.engine.SimpleEngine.popen_uci("/engines/miso", timeout=10) as engine:
    expected = f"Miso {sys.argv[1]}"
    if engine.id.get("name") != expected:
        raise SystemExit(f"Expected {expected!r}, got {engine.id.get('name')!r}")
    print(f"UCI name: {expected}")
    result = engine.play(board, chess.engine.Limit(depth=1))
    if result.move not in board.legal_moves:
        raise SystemExit(f"Illegal opening move: {result.move}")
    print(f"Legal opening move: {result.move}")
PY
