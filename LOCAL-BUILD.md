# Local build adaptations

**This branch is not meant for upstream.** It carries three small changes that let the tree
build from a non-interactive shell — a CI job, a script, an editor task runner — instead of a
terminal. Nothing here changes the produced binaries.

Everything else in this fork is branched off `m21-revival`, which does **not** include these
changes, so no pull request ever carries them by accident.

## What is changed and why

### `makefile` — `tty -s` no longer aborts the build

```make
tty -s || true
```

`setup:` starts with `tty -s`, which fails when stdin is not a terminal and takes the whole
build down with it. The check exists to guard the `docker run -it` below, but this branch also
drops the `-t` (see next item), so the requirement no longer holds. The `|| true` keeps the
line as documentation of the original intent while letting a headless run through.

### `makefile.toolchain` — `docker run -i` instead of `-it`

```make
docker run -i --rm -v $(HOST_WORKSPACE):$(GUEST_WORKSPACE) $(PLATFORM)-toolchain /bin/bash -c '...'
```

`-t` allocates a pseudo-TTY, which fails outright with `the input device is not a TTY` when
there is no terminal attached. The build runs a single non-interactive `bash -c`, so the
pseudo-TTY was never needed.

### `makefile.toolchain` — `make -j8` inside the container

The container ran a serial `make`. On a multi-core host this is the difference between a build
you wait on and a build you walk away from. Adjust the number to taste, or drop it if you hit
a race in a core's makefile.

## Also worth knowing

`releases/` must exist before `make <platform>` runs — `RELEASE_NAME` does a `find` in it
during setup, before anything creates it. `mkdir -p releases` once and it stays fixed.

## Using this branch

Rebase it onto whatever you are building:

```bash
git checkout local-build-adaptations
git rebase turbo-buttons
```

Or cherry-pick the single commit onto a throwaway branch. Keep it off anything that becomes a
pull request.
