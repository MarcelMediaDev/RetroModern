# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Tools/check_live.py
#  Description: Exercises the stdio MCP adapter with optional live host coverage.
# ======================================================================================================================

"""Run with --pid N to include real MCP requests against a development host."""

import argparse
import base64
import json
from pathlib import Path
import subprocess
import sys


def check(pid, capture):
    packets = [
        dict(id=1, method="initialize", params=dict(protocolVersion="2025-06-18")),
        dict(method="notifications/initialized"),
        dict(id=2, method="tools/list"),
        dict(id=3, method="tools/call", params=dict(name="discover")),
        dict(id=4, method="tools/call", params=dict(name="inspect_entity", arguments={"guid": 7})),
        dict(id=5, method="tools/call", params=dict(name="get_status", arguments={"pid": -1})),
        dict(id=6, method="ping"),
    ]
    if pid:
        for index, name in enumerate(["get_status", "get_capabilities", "get_reload_history"], 7):
            packets.append(dict(id=index, method="tools/call", params=dict(name=name, arguments=dict(pid=pid))))
        if capture:
            packets.append(dict(id=10, method="tools/call", params=dict(name="capture_screenshot",
                                                                      arguments=dict(pid=pid))))
    source = "{\n" + "".join(json.dumps(dict(jsonrpc="2.0", **item)) + "\n" for item in packets)
    run = subprocess.run([sys.executable, "-B", str(Path(__file__).with_name("live.py")), "mcp"],
                         input=source, text=True, capture_output=True, check=True, timeout=30)
    replies = [json.loads(line) for line in run.stdout.splitlines()]
    assert len(replies) == len(packets)
    assert replies[0]["error"]["code"] == -32700
    assert replies[1]["result"]["protocolVersion"] == "2025-06-18"
    tools = replies[2]["result"]["tools"]
    assert all(t["inputSchema"]["type"] == t["outputSchema"]["type"] == "object" for t in tools)
    found = replies[3]["result"]["structuredContent"]["instances"]
    assert replies[4]["result"]["isError"] and replies[5]["result"]["isError"]
    assert replies[6]["result"] == {}
    if pid:
        assert pid in found
        assert replies[7]["result"]["structuredContent"]["protocol"] == 1, replies[7]
        methods = replies[8]["result"]["structuredContent"]["methods"]
        assert set(methods) == {"engine." + t["name"] for t in tools if t["name"] != "discover"}
        assert "checks" in replies[9]["result"]["structuredContent"]
        if capture:
            result = replies[10]["result"]
            assert not result.get("isError"), result["content"][0]
            image = result["content"][1]
            assert image["type"] == "image" and image["mimeType"] == "image/png"
            assert base64.b64decode(image["data"]).startswith(b"\x89PNG\r\n\x1a\n")
    print(f"Passed MCP stdio checks for {len(tools)} tools. Live PID: {pid}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pid", type=int)
    parser.add_argument("--capture", action="store_true")
    args = parser.parse_args()
    if args.capture and not args.pid:
        parser.error("--capture requires --pid")
    check(args.pid, args.capture)
