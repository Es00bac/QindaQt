# qindaqt-keyringctl

`qindaqt-keyringctl` is the supported way for a program, script or AI agent to
tell the keyring **why** it needs access, and to lock, unlock and inspect the
default keyring from a shell. It installs to `bin/` with the native keyring
(`QindaQtKeyring` component) and talks to the daemon only over D-Bus: the
standard Secret Service plus the native `DeclareReason` method. The decision is
[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md);
the daemon side is described in
[Declared reasons and agent recognition](../architecture/keyring-daemon.md#declared-reasons-and-agent-recognition).

```text
qindaqt-keyringctl run    --reason TEXT -- COMMAND [ARGS...]
qindaqt-keyringctl unlock --reason TEXT
qindaqt-keyringctl lock
qindaqt-keyringctl status
```

## Commands

| Command | Behaviour | Exit status |
|---|---|---|
| `run --reason TEXT -- COMMAND [ARGS...]` | Declares the reason, starts `COMMAND` (searched in `PATH`) with inherited stdin/stdout/stderr and environment, keeps its bus connection until the command exits, then exits with the command's status. | The command's status; 128 + N when it was killed by signal N; 127 when it cannot be executed (a message names the reason). |
| `unlock --reason TEXT` | Declares the reason, resolves the `default` alias with `ReadAlias`, calls the standard `Unlock`, and completes the returned prompt with `Prompt("")` and `Completed`. Success is judged by the collection's own `Locked` property, never by the signal alone. Returns at once, asking nothing, when it is already unlocked. | 0 unlocked; 1 denied, timed out (5 minutes), or no default keyring exists yet; 2 service unavailable. |
| `lock` | Standard `Lock` on every collection the service lists. | 0 all locked; 1 not every collection could be locked; 2 service unavailable. |
| `status` | Prints `unlocked` or `locked` for the default keyring. A keyring that does not exist yet prints `locked` and a note on stderr. | 0 unlocked; 1 locked; 2 service unavailable. |

Usage errors (`--reason` missing or empty for `run`/`unlock`, unknown command,
`run` without a command after `--`, `--reason` given to `lock` or `status`)
print the message and usage text to stderr and exit **64**. `--help` prints the
usage text to stdout and exits 0.

`--reason` is one English sentence saying why the work needs the keyring. The
daemon normalises whitespace (newlines and tabs become single spaces), trims it,
and accepts 1 to 600 characters that fit 2048 UTF-8 bytes. If the daemon refuses
the declaration, or cannot be reached, `run` and `unlock` print a **warning** to
stderr and carry on; the keyring prompt then says that no reason was given. The
reason is the requester's own unverified statement, and the dialog says so.

## What the declaration covers

The reason is bound to the `qindaqt-keyringctl` process (PID and start time)
and its bus connection. Keyring requests made by `COMMAND` and anything it
starts, while keyringctl is alive, show the reason with the source
`qindaqt-keyringctl (PID n)`. It disappears the moment keyringctl exits or
disconnects, so a finished command never leaves a reason behind. A command that
detaches from its parent (a daemonised grandchild reparented to PID 1) is no
longer a descendant and gets no reason.

`run` starts the command with `posix_spawnp`, not a bare `fork`, because the Qt
D-Bus worker thread is already running. The command receives default signal
dispositions and an empty signal mask. `SIGTERM` and `SIGHUP` sent to
keyringctl are forwarded to the command. `SIGINT` and `SIGQUIT` are held off
instead, because a terminal already delivers them to the whole foreground
group, command included; otherwise the wrapper would die first and drop the
reason while the command is still running.

## Environment

Only the session bus is needed. keyringctl uses `DBUS_SESSION_BUS_ADDRESS` when
set. Otherwise (a process started by `sshd` normally has no bus address, no
`DISPLAY` and no `WAYLAND_DISPLAY`) it connects to `$XDG_RUNTIME_DIR/bus`, then
`/run/user/UID/bus`, accepting only a socket owned by the caller. It never
launches a bus through X11. No display variable is read or required.

`status` and `lock` never start the keyring service (they pass no-autostart to
the bus); `run` and `unlock` may, as any Secret Service client may.

## Over SSH

A request made by a command started in an SSH login is marked by the daemon:
when the process ancestry reaches a process the daemon cannot read (another
user's, or one that hides its executable) whose kernel name begins `sshd`, a
declared reason's source gains ` (arrived through an SSH login)`, and a request
with no reason and no recognised local agent is attributed to `A remote SSH
session`. This is observed from the process tree only; nothing about the remote
host is looked up. An agent working on another machine should therefore still
use `qindaqt-keyringctl run --reason ... -- COMMAND` in its `ssh` command.

## Native method

`org.qindaqt.Keyring1.DeclareReason(s reason) -> b` at
`/org/freedesktop/secrets`. Same-UID callers only. Returns false for an
unprovable caller, an out-of-bounds reason, or a 65th live declaration; a false
return changes nothing. See the daemon page for the binding, replacement and
removal rules.

## Examples

```sh
# An agent's keyring consumer
qindaqt-keyringctl run --reason "Sign in to the mail account to fetch today's invoices" -- mail-fetch --account billing

# Ask the owner to unlock before a long unattended job
qindaqt-keyringctl unlock --reason "The nightly report needs the database password" || exit 1

# Scripted checks
qindaqt-keyringctl status && echo ready
qindaqt-keyringctl lock
```

## Verification

`tst_keyringctl_options` covers argument parsing. `test_keyringctl.py` runs the
real executable against a private-bus daemon with the scripted prompt helper:
status/lock/unlock round trips, denial, `run` status/stdio/environment
pass-through, exit 127, `SIGTERM` forwarding, a rejected reason, the service
being absent, and an `sshd`-like environment with only `XDG_RUNTIME_DIR`.
Nothing touches the live bus or keyring.
