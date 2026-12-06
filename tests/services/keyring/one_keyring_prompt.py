#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic private-bus fixture only: picks the password by collection and logs each request."""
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
sys.stdout.buffer.write(choices.get(collection,"synthetic-keyring-password").encode())
