# TODO

## Biggest visible gap
- [x] Read string/buffer contents from the tracee (`process_vm_readv` or `PTRACE_PEEKDATA`) so `ARG_STR`/`ARG_BUF` print `"/etc/passwd"` instead of a pointer. Quote and escape non-printable chars.
- [ ] Decode `ARG_FLAGS` / `ARG_MODE` symbolically (`O_RDONLY|O_CLOEXEC`, `0644`).

## Correctness bugs
- [ ] `main.c:39` — bounds-check `info.entry.nr` and handle unknown syscalls. Use the existing `syscall_lookup` helper in `syscalls.h:418`.
- [ ] `main.c:38,83` — don't assert on `info.op`. Handle signal-stops: check `WIFSTOPPED`/`WSTOPSIG`, forward non-`SIGTRAP|0x80` signals via the `data` arg to `PTRACE_SYSCALL`.
- [ ] `main.c:64` — `ARG_OFF` uses `%d`; off_t is 64-bit, use `%lld`.
- [ ] Write trace output to stderr, not stdout (it mixes with the tracee's stdout today).
- [ ] `main.c:91` — propagate the child's exit status instead of always returning 0.

## Features
- [ ] Follow forks/clones (`PTRACE_O_TRACEFORK|TRACEVFORK|TRACECLONE`), i.e. `-f`.
- [ ] PID prefix on each line (needed once `-f` lands).
- [ ] `-e` syscall filtering.
- [ ] `-o outfile`.
- [ ] `-c` counting / `-t` timestamps.
- [ ] `-p PID` attach mode.

## Style
- [ ] Drop the `> ` entry prefix — real strace keeps entry+exit on one line with no marker.
- [ ] Clean up `(void *)sizeof(info)` casts at `main.c:36,81`.
