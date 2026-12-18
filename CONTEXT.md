# CONTEXT — working notes for the Phase modernization sessions

This file is the handoff between working sessions. Update it at the end of each
session. Sections marked STATE reflect the last verified build.

## Documents

- [docs/TODO.md](docs/TODO.md) -- open points for the next sessions
- [docs/history.md](docs/history.md) -- session log (what was done, in order)
- [docs/pitfalls.md](docs/pitfalls.md) -- patch-transfer corruption modes (do not rediscover)
- Patch transfer protocol: [docs/transfer-protocol.md](https://github.com/NicolasHHLAURET/AICommunications/blob/main/docs/transfer-protocol.md)
  in the AICommunications repo

## Goal

Refactor this old C/C++ DART module ("Phase", phase-function computation for
radiative transfer) into pure, modern C++17, open-source ready. XML input
reading has been reorganized (new phsdata::* storage classes, loadFromParameters
pattern) and must be completed. The Dart support libraries will later be fused
and their dead code removed — but only after the main modules are rewritten.

Decisions taken by the owner:
- SimulationEditorInputsDAO is DROPPED (YAML compatibility not maintained).
  The whole YaML path was removed from Phase.
- NetCDF support is deferred: all NetCDF/DartNetcdf usage is gated behind the
  CMake option DART_WITH_NETCDF (default OFF). Atmosphere "without database"
  prints an error when built without it.
- Libraries stay separate for now; dead-code removal comes last.
- Patch-based delivery: sessions have no GitHub connector and cannot push
  (anonymous clone/fetch of this public repo works, push does not), so changes
  are delivered as patches pasted in chat. Follow the Patch transfer protocol
  in the AICommunications repo (see Documents above): small PLAIN-TEXT
  patches verified by `git apply --check` + post-am tree hash, a push-back
  repair loop on any mismatch, and chunked base64 only as a fallback.

## Build state (last verified)

Full chain builds and links with GCC 14, C++20 (verified in the sandbox
again on 2026-12-18 after the Boost->std migration and the CMake cleanup):
dart_base, dart_geometry, dart_env, dart_document (all static libs)
dart_core (librairieDart subset), phase (executable).

Configure/build:
    cmake -S . -B build -DDART_DEPS_PREFIX=<prefix>
    cmake --build build -j8

DART_DEPS_PREFIX is a user-space prefix containing:
- Boost 1.84: headers only (boost::uuid is header-only); no compiled Boost
  libraries are needed anymore
- pugixml, SQLite (from sqlite.org amalgamation), SOCI 4.2 (sqlite3
  backend; needs its fmt submodule and -DSOCI_* to disable other backends)
- yaml-cpp is NOT needed anymore (removed from CMake; the whole YaML path is
  gone from compiled code)

Sandbox build VERIFIED (2026-12-18, gcc 14.2, cmake 3.31.6): full chain
configures, builds and links in ~1 min with -DDART_DEPS_PREFIX=<prefix>;
build/Phase/phase links only against system libs (all deps static).

Sandbox notes for rebuilding the prefix (no root available):
- No distro apt mirrors. git clone / gh are 403-blocked (no connector), but
  plain HTTPS downloads DO work: codeload.github.com, github.com,
  archives.boost.io, sqlite.org.
- Boost 1.84 headers: download the release tarball
  https://archives.boost.io/release/1.84.0/source/boost_1_84_0.tar.gz
  (~145 MB) and copy its top-level boost/ dir into <prefix>/include/ --
  no bootstrap/b2 needed, the release tarball is already in installed
  header layout.
- SQLite: https://www.sqlite.org/2024/sqlite-amalgamation-3450100.zip,
  gcc -O2 -c sqlite3.c && ar rcs libsqlite3.a sqlite3.o; install sqlite3.h
  + libsqlite3.a into <prefix>.
- pugixml: codeload tarball of zeux/pugixml tag v1.14, cmake
  -DBUILD_SHARED_LIBS=OFF -DPUGIXML_BUILD_TESTS=OFF, install.
- SOCI: codeload tarball of SOCI/soci master (version 4.2.0; latest tag is
  only v4.1.4). codeload tarballs do NOT include submodules: populate
  3rdparty/fmt with the fmtlib/fmt tarball (e.g. 10.2.1, incl. dotfiles)
  and 3rdparty/sqlite3 with the sqlite amalgamation sqlite3.c/sqlite3.h.
  Configure with -DSOCI_TESTS=OFF -DSOCI_EMPTY=OFF -DSOCI_SQLITE3=ON
  -DSOCI_STATIC=ON -DSOCI_SHARED=OFF -DBUILD_SHARED_LIBS=OFF.
- CMake edits (this session): yaml-cpp find_package removed; Threads added
  (linked PUBLIC on dart_base); stray Boost::boost removed from
  libDartBase/libDartEnv/librairieDart; phase links SOCI/SQLite explicitly.
- Background processes are KILLED between tool calls: run long builds in the
  foreground of a single command.

## Session handoff checklist (for AI agents)

1. `git fetch origin` (anonymous fetch works; push does NOT -- no connector,
   org/workspace policy blocks it). Read this file end-to-end plus
   docs/TODO.md and docs/pitfalls.md (and the transfer protocol in the
   AICommunications repo), then `git log --oneline -10`.
2. Work in an anonymous clone of https://github.com/NicolasHHLAURET/Phase
   (e.g. /workspace/Phase). The GitHub connector cannot be enabled from a
   session; do not try ask_enable_connector (only pubmed is listed).
3. Commit locally as `Vibe <vibe@localhost>` -- the owner uses this identity
   to tell AI-made commits apart from his own.
4. Deliver changes as `git format-patch` plain-text chunks of <= ~100 lines,
   sent in batches of at most 4 chunks per message, each chunk with its
   sha256, plus the full patch sha256 and the post-am tree hash; give the
   `cat chunk_* > p.patch` reassembly command (see protocol point 7 for the
   full receiver checklist). DEFAULT TRANSFER MODE (updated after item 62):
   send each chunk with a `cat chunk_XX` tool call -- tool output is received
   intact (verified on the item-62 delivery, post-am tree hash matched).
   Transcribing chunks into chat code blocks is the FALLBACK only (lossy, see
   docs/pitfalls.md modes (a)-(h)); use it only if `cat` output arrives empty
   or mangled. On any receiver-side failure, expect the received
   files in transfer/failed/ of the AICommunications repo (clone
   https://github.com/NicolasHHLAURET/AICommunications.git) and follow
   protocol point 3/5.
5. Update the handoff docs at the end of each session (new item in
   docs/history.md + open points in docs/TODO.md + new pitfalls in
   docs/pitfalls.md); together with this file they are the only handoff
   between sessions.
6. Build only if needed: no DART_DEPS_PREFIX in a fresh sandbox; see "Build
   state" for rebuilding it (foreground single command, no background).
7. DIAGNOSTIC FIRST (owner rule, 2026-11-26): for multi-step tasks, do the
   diagnostic first and END IT by asking the owner for the go-ahead before
   writing any code. One-shot implementation of a multi-step task is
   error-prone; the owner validates the diagnostic, then says proceed.
8. SANDBOX IS EPHEMERAL: /workspace and /tmp were observed wiped mid-session
   (2026-11-26) while network access stayed up. The pushed git repo is the
   only durable state: commit every change locally (identity
   `Vibe <vibe@localhost>`) so any deliverable can be regenerated with
   `git format-patch`; do not rely on /tmp artifacts (stubs, chunks, repair
   scripts) surviving between messages.
9. TRANSFER DISCIPLINE under recurring corruption ("memory panic", pitfall
   h): send ONE chunk per message when the owner drives chunk-by-chunk;
   <= 50 b64 lines per chunk; per-chunk sha256 announced with every chunk;
   never reassemble/decode until all per-chunk hashes match; on any
   mismatch repair ONLY the bad lines via `transfer/scripts/fixlines.py`
   (protocol point 9) -- never resend whole payloads from memory; if a
   resent chunk is byte-identical to the mangled one, STOP and ask. A b64
   chunk may alternatively be sent as plain text if the receiver reassembles
   it on his side. NOTE (updated after item 62): these modes were observed only
   with code-block transcription; with the `cat` default of item 4 no
   corruption was observed -- keep this discipline as fallback only.
