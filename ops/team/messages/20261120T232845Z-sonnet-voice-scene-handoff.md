# voice-scene handoff

- Candidate: commit on work/voice-scene (see git log)
- Tests: window-management geometry_codec 8, context_controller 12, qt_endpoint (3 CTest rows pass); mkdocs strict and validate-docs pass
- KWin objects (scene, runtime, hybridwindowmanagement) compile; no nested-compositor/native-probe scenario run
- RenamePage is an ordinary topology mutation, persisted with container topology like other page state
