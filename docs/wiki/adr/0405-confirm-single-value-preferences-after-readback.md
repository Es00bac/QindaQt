# ADR-0405: Confirm single-value preferences after readback

Status: Accepted; candidate implementation, release gates pending.

Date: 2026-10-17

## Context and decision

A successful Settings1 Commit reply establishes an applied revision, not the
consumer's fresh effective snapshot. New option editors need that distinction
without each inventing a partial local replica.

Public SettingsClient owns ConfirmedValueWriter. It borrows a dedicated client
and serializes one scoped key at a time; no other caller may mutate that client
while the writer is in flight. Confirmation requires the original unique owner
and epoch, a snapshot notification newer than dispatch, revision at least the
Applied result, and an exact value match. A fresh differing value reports a
conflict. Owner loss, malformed/uncertain completion and the bounded readback
deadline retire the intent. Nothing automatically replays an uncertain mutation.

The client remains the sole replica/transport authority. The helper creates no
service, settings schema, persistence implementation or multi-key transaction.
Editors must say saved only after confirmation and separately report whether a
runtime executor is present. SaverConfiguration shares this helper between
Settings and passive visual hosts; only editor instances admit writes.
