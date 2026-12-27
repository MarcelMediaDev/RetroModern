# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Tools/check_developer_pipe.py
#  Description: Exercises framing errors and reconnects against a running development host.
# ======================================================================================================================

"""Exercise a running development host's framing, disconnect handling and discovery."""

import argparse
import errno
import json
import struct
import time


def connect(pid):
    path = rf"\\.\pipe\RetroModern.Live.v1.{pid}"
    deadline = time.monotonic() + 3
    while True:
        try:
            return open(path, "r+b", buffering=0)
        except OSError as exc:
            if time.monotonic() >= deadline:
                raise TimeoutError(f"Host {pid} did not accept a connection") from exc
            time.sleep(0.025)


def read_frame(pipe):
    header = pipe.read(4)
    if len(header) != 4:
        raise EOFError("No frame")
    length, = struct.unpack("<I", header)
    assert 0 < length <= 1048576
    data = bytearray()
    while len(data) < length:
        part = pipe.read(length - len(data))
        if not part:
            raise EOFError("Partial frame")
        data.extend(part)
    return json.loads(data)


def probe(pid):
    for size in (0, 1048577):
        with connect(pid) as pipe:
            pipe.write(struct.pack("<I", size))
            try:
                assert not pipe.read(1)
            except OSError as exc:
                # The Windows CRT also maps a disconnected named pipe to EINVAL.
                if exc.errno not in (errno.EINVAL, errno.EPIPE):
                    raise
    with connect(pid) as pipe:
        pipe.write(struct.pack("<I", 888) + b"partial")
    with connect(pid) as pipe:
        pipe.write(struct.pack("<I", 1) + b"{")
        assert "error" in read_frame(pipe)
    for index in range(3):
        with connect(pid) as pipe:
            req = dict(version=1, id=str(index), method="engine.get_capabilities", params={})
            data = json.dumps(req).encode()
            pipe.write(struct.pack("<I", len(data)))
            pipe.write(data[:8])
            pipe.write(data[8:])
            response = read_frame(pipe)
            assert response["version"] == 1 and response["id"] == req["id"], response
            assert "engine.get_status" in response["result"]["methods"], response
    print(f"Developer pipe {pid} passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pid", type=int)
    probe(parser.parse_args().pid)
