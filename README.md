# ini-fuzz

A small, allocation-free INI parser plus a libFuzzer harness that hammers it
with hostile input. It exists to make config-parser bugs cheap to find and
cheap to reproduce on a laptop, before they land in a daemon's startup path.

## What and why

Config parsers sit in a privileged spot: they run early, often as root, on
files that may come from a package, a container image, or a CI cache. A
one-byte over-read or an unbounded copy in that path is a reliable crash, and
occasionally worse. `ini-fuzz` pairs a deliberately simple parser
(`ini_parser.c`) with a harness (`fuzz_ini.c`) that asserts parser invariants
after every input, so libFuzzer can explore corner cases without any
filesystem or heap traffic inside `ini_parse`.

## Threat model

- **Adversary:** anyone who can influence a `.ini` file the process reads
  (upstream repo, build artifact, mounted volume).
- **Trust boundary:** `ini_parse` receives an untrusted byte buffer of
  arbitrary length. It must never read or write outside the buffer or the
  fixed-size `ini_config`.
- **In scope:** missing terminators, truncated lines, CRLF endings, duplicate
  keys, empty values, oversized sections/keys/values, embedded NULs.
- **Out of scope:** semantic validation of values, include directives, and
  merge order across multiple files.

## Layout

```
ini_parser.h   public types and bounds (line/key/value/section limits)
ini_parser.c   the parser: sections, key=value pairs, # and ; comments
fuzz_ini.c     LLVMFuzzerTestOneInput plus a standalone file driver
Makefile       libFuzzer build (clang) and standalone build (any C11 compiler)
```

## Build and usage

Requires clang with libFuzzer (for the fuzzer) or any C11 compiler (for the
standalone driver).

```sh
# libFuzzer target
make
mkdir -p corpus
./fuzz_ini -max_len=4096 corpus

# standalone driver with gcc/clang, no libFuzzer needed
make standalone CC=gcc
./fuzz_standalone sample.ini
```

`fuzz_standalone` prints the parsed status and entries, which doubles as a
quick way to inspect what the parser accepted.

## Reproduction and mitigation

When the fuzzer traps (`__builtin_trap`), it writes the offending input to a
`crash-*` file in the working directory. Reproduce a crash with:

```sh
make standalone CC=gcc
./fuzz_standalone crash-<sha1>
```

Every parser bug found this way should land with the crashing input committed
under `corpus/` and a regression case in `tests/test_ini_parser.c`; the fix
is the narrow bound or terminator check that makes the invariant hold.

## License

MIT, see `LICENSE`.
