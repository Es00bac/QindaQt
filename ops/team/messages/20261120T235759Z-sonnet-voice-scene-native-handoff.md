# voice-scene native handoff

- Native probe extended (native_probe_scene.cpp); run_native.py passed at single-1080p and single-1080p-150 (8 Qt checks each)
- Harness fix: runner/driver no longer read the hardened compositor /proc maps (denied under ptrace_scope=1); Qt loader trace is required instead
- No product defect found in describe() or rename-tab
- Not run: installed session, real Gabbee, hardware
