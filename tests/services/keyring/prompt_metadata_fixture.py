# SPDX-License-Identifier: GPL-3.0-or-later
"""Bounded QMP3 decoder for isolated synthetic prompt helpers."""
import sys

def read_metadata():
    frame = sys.stdin.buffer.read(16385)
    assert 30 <= len(frame) <= 16384 and frame[:4] == b"QMP3"
    cursor = 4
    def number(size):
        nonlocal cursor
        assert cursor + size <= len(frame)
        value = int.from_bytes(frame[cursor:cursor+size], "big")
        cursor += size
        return value
    def text(limit):
        nonlocal cursor
        size = number(2)
        assert size <= limit and cursor + size <= len(frame)
        value = frame[cursor:cursor+size].decode("utf-8")
        assert "\0" not in value
        cursor += size
        return value
    result = {"pid": number(4), "uid": number(4)}
    for key, limit in [("label",1024),("caller",256),("executable",4096),("operation",32),("application",256)]:
        result[key] = text(limit)
    count = number(1)
    assert count <= 6
    result["parents"] = [text(1024) for _ in range(count)]
    for key, limit in [("reason",2048),("reasonSource",1024),("agent",128)]:
        result[key] = text(limit)
    flags = number(1)
    assert flags <= 1
    result["adoptsLoginPassword"] = flags == 1
    assert cursor == len(frame)
    return result
