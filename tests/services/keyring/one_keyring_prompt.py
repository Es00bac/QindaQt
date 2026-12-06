#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic private-bus fixture only: picks the password by collection and logs each request.

A plain stand-in for the prompt window (it has no executable-identity or dumpability
properties, which the daemon must not depend on). When the daemon offered the sign-in
field (ADR-0467 adoptsLoginPassword) it answers like the window: a QKP1 frame holding the
keyring password and the "signin" entry of the password table (empty when absent)."""
import json
import os
import pathlib
import sys
from prompt_metadata_fixture import read_metadata
metadata = read_metadata()
collection = sys.argv[sys.argv.index("--collection")+1]
metadata["collection"] = collection
runtime = pathlib.Path(os.environ["XDG_RUNTIME_DIR"])
with (runtime/"prompt-requests.jsonl").open("a") as log:
    log.write(json.dumps(metadata)+"\n")
choices = {}
table = runtime/"prompt-passwords.json"
if table.exists():
    choices = json.loads(table.read_text())
password = choices.get(collection,"synthetic-keyring-password").encode()
if sys.argv[sys.argv.index("--action")+1] == "change-password":
    new = b"synthetic-changed-password"
    sys.stdout.buffer.write(b"QKP1"+len(password).to_bytes(2,"big")+len(new).to_bytes(2,"big")+password+new)
elif metadata["adoptsLoginPassword"]:
    sign_in = choices.get("signin","").encode()
    sys.stdout.buffer.write(b"QKP1"+len(password).to_bytes(2,"big")+len(sign_in).to_bytes(2,"big")+password+sign_in)
else:
    sys.stdout.buffer.write(password)
