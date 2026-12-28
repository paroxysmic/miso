# Miso

Miso is a C chess engine that communicates over standard input and output using UCI.

## Run with Docker

Build the image and check that the engine responds to UCI commands.

```sh
docker build -t miso:local .
printf 'uci\nisready\nposition startpos\ngo perft 3\nquit\n' | docker run --rm -i miso:local
```

Look for `uciok`, `readyok` and `Nodes searched: 8902`. The last line counts legal
move sequences three plies deep from the starting position.

Run `./tests/container.sh` for the same checks plus a test that copies the engine
into a temporary directory and launches it with the UCI client in the official
lichess-bot image. The test checks one legal opening move. It uses no Lichess
account and disables networking in the test containers. Docker needs registry
access to pull missing images.

## Use with a UCI client

The image runs as UID and GID 65532. It contains a statically linked Linux
executable at `/usr/local/bin/miso` and BusyBox for copying it to a shared volume.
For example, an init container can run the following command with a writable
`/engines` mount.

```sh
cp /usr/local/bin/miso /engines/miso
```

Mount that volume read-only at `/engines` in the client container. Both containers
must use the same CPU architecture. For lichess-bot, set these fields in the
[bridge configuration](https://github.com/lichess-bot-devs/lichess-bot/wiki/Configure-lichess-bot).

```yaml
engine:
  dir: /engines
  name: miso
  protocol: uci
  ponder: false
  uci_options: {}
```

The bridge runs separately and manages its own credentials. Check timed play
and position handling before using a build for live games.

## Releases

GitHub Actions tests Linux AMD64 and ARM64 on pull requests, pushes to
`master` and published releases. Use `v1`, `v2` and so on for major releases
and `v1.1`, `v1.2` and so on for smaller updates. The workflow also accepts
three-part versions and tags without the leading `v`.

Once both tests pass, a stable release tagged `v1` publishes
`ghcr.io/paroxysmic/miso:1`. The binary keeps the original tag in its UCI
name (`id name Miso v1`), which lichess-bot shows in response to `!name`.
Forks publish under their own namespace. To allow anonymous pulls, the
package owner can make the package public after the first release.

Local builds report `Miso dev` by default. To test a versioned build
locally, use `make main MISO_VERSION=v1` or run the following commands.

```sh
docker build --build-arg MISO_VERSION=v1 -t miso:versioned .
./tests/container.sh miso:versioned v1
```
