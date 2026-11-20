# ADR-0462: Describe the scene to the voice command provider

- Status: Accepted
- Date: 2026-11-20
- Supersedes: None

## Context

[ADR-0301](0301-share-semantic-window-management-with-voice.md) lets the enabled
Voice1 provider mutate windows through typed commands whose targets resolve by
server-issued id or unique name. Gabbee is gaining an LLM-based command
interpreter. Composable utterances such as "put this in Bob's container on the
coding tab" need container names, tab names and window ids that name-only
resolution cannot express: the interpreter cannot choose a target it cannot see.

## Decision

Add a read-only `DescribeScene` method to `org.qindaqt.WindowManagement1`. It
returns a bounded, compact JSON snapshot of live windows, containers and tabs
under exactly the authority that already admits `BeginCommand`: a unique bus
owner accepted by `Authority`, no locked session, and the per-owner rate limit.
It creates and consumes no command context. Denied or limited replies carry only
version, status and message. Ids stay server-issued and are the same ids
`target.id` accepts; the provider's own surfaces are omitted. Add a `rename-tab`
operation (appended after `launch`, existing ordinals unchanged) so a spoken tab
name can be applied once the interpreter can see page indices.

Each window row also carries its exported `com.canonical.dbusmenu` service and path (validated, else empty) because the provider needs that address to offer commands such as "File > Save As" by voice; the address is already discoverable by any session-bus client, so this discloses nothing new.

Window titles are already visible to that provider through KWin scripting, so
this adds no new disclosure class. The listing is a point-in-time snapshot with
no subscription; stale ids fail through the existing stale/unavailable results.
After opt-out, owner replacement or lock, no listing is returned.

## Consequences

The interpreter can emit exact-id composable commands. The compositor gains one
more read path that must remain bounded (64 windows, 32 containers, 32 tabs, 32
window ids per tab, 128 UTF-16 units per string, under 64 KiB) and read-only.
Clients detect support by calling the method; capabilities list operations only.

## Rejected alternatives

- Letting the provider scrape `CompositorShell1`: that interface requires the
  panel-role credential, which the provider must not hold.
- A scene-change subscription signal: a hotkey-scoped snapshot is enough and a
  signal widens the standing disclosure surface.
- Shipping full topology JSON: exposes persistence-shaped internals and
  unbounded data the interpreter does not need.

See [Native semantic commands](../architecture/window-management-commands.md)
and [Voice input](../architecture/voice-input.md).
