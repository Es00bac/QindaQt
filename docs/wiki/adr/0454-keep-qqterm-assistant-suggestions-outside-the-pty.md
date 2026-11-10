# ADR-0454: Keep QQ_Term assistant suggestions outside the PTY

- **Status:** Accepted
- **Date:** 2026-11-10
- **Owners:** First-party applications

## Context

QQ_Term needs model-assisted command completion and a way to describe shell
tasks in plain English. The PTY can host shell editors, password prompts, and
full-screen programs. Their input and output have no common protocol for
extracting an editable command line or sharing it with a remote provider.

## Decision

QQ_Term owns separate command-prefix and Plain English editors. A request
sends the editor contents, mode and a recognized shell name to a provider the
user configured. Provider/model choices belong in QQ_Term's existing INI
store. CLI authentication stays with the installed provider binary. Direct
HTTPS adapters use Qt Network and provider-specific keys from the launch
environment. Every provider request is explicitly initiated and cancellable.

Providers return a bounded, plain-text explanation and one validated command
line. The provider controller has no PTY interface. The window offers Copy
and, when the shell is in the foreground, Insert. Insert uses QQ_Term's
existing paste path. Enter at the shell submits the command.

## Consequences

The terminal can use Codex, Claude Code, GLM and OpenRouter while keeping shell
input, output and clipboard data inside the application unless the user
enters it in the assistant. Provider connections and UI objects are created on
demand. Completion operates on its own editor and works across shell families
without shell-specific plugins. Verification uses synthetic provider replies
and isolated PTYs before live account qualification.

[Terminal integration and feature status](../apps/terminal.md).
