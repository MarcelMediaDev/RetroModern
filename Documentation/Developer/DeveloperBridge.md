# Developer Bridge

## Windows transport

Debug and Dev hosts open one local named pipe per process. The host log reports its path. Look for `\\.\pipe\RetroModern.Live.v1.<pid>`. Release omits the transport. Discovery by name does not establish trust. Verify the server PID before sending commands. Use only trusted development hosts, accounts and project files. Every local process with access under the same Windows user can request the advertised development commands. There is no separate per-tool authorization.

The pipe uses a [Windows security descriptor](https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-security-and-access-rights) with a single allow entry for the process user's SID. Creation requests first-instance exclusivity and rejects remote clients. Creation failure disables the endpoint. No network port is opened.

## Version 1 framing

1. Open the local pipe for reading and writing in binary mode.
2. Send a little-endian unsigned 32-bit byte count followed by one UTF-8 JSON object, without a byte-order mark. The count excludes the header.
3. Read the same framing in reply. Both payloads must be between 1 and 1,048,576 bytes. Invalid lengths, truncated frames and oversized replies cause disconnection.
4. Close after reading the reply. Open a fresh connection for every command. One client is served at a time. Retry a busy open with a deadline.

Example discovery request

```json
{"version":1,"id":"probe-1","method":"engine.get_capabilities","params":{}}
```

Check the echoed ID and version, then inspect `result.methods`. For application errors, inspect the `error` object. Never infer success from the presence of a connection.

## Cancellation and verification

The worker enforces a five-second deadline from connection through reply. A bounded mailbox transfers one request to the frame thread. The worker handles partial I/O and checks for client departure while waiting. Shutdown signals cancellation and joins before releasing the handles. A timeout or disconnect can race dispatch. Already-started operations can finish without delivering a reply. Inspect state before repeating a mutation.

Run `python Tools/check_developer_pipe.py <pid>` against a trusted idle development instance. It sends invalid lengths, a partial write, malformed JSON and fragmented discovery requests. This is a live integration check and does not launch an engine or alter the project.

## Command line

Use Windows Python 3.10 or newer. The adapter uses the standard library. Run from the repository root. The JSON dispatcher accepts at most 64 KiB per request. Each CLI invocation prints the result object to stdout. Errors go to stderr and set a nonzero exit status.

```powershell
python Tools/live.py discover
python Tools/live.py --pid 1234 get_status
python Tools/live.py --pid 1234 get_capabilities
python Tools/live.py --pid 1234 list_entities '{"world":"host","offset":0}'
python Tools/live.py --pid 1234 get_errors
```

Replace 1234 with a discovered PID. Omitting the PID works only with one endpoint. The adapter verifies the server PID and asks Windows to limit named-pipe impersonation to identification. Use a trusted host and inspect its capabilities before invoking a command. Pass a JSON object as the last argument, or use `-` to read JSON from stdin. CLI and MCP names omit the wire prefix `engine.`.

- For `list_entities` or `list_scripts`, pass the returned `nextOffset` as `offset` for subsequent pages. For `inspect_entity` and `inspect_resource`, supply the GUID. For `inspect_component` add the component name as `component`. For `get_component_property` add `property` too. The optional `world` is `host` or `guest`.
- Use `set_reload_mode` with `{"automatic":false}` for controlled checks. Edit the source, run `reload_all_changed`, inspect `checks` for IDs and failure counts, then run `get_errors`. Inspect `get_reload_history` if automatic checks already applied the change. Project reload commands check changed resources across the project. Restore automatic mode with `{"automatic":true}`.
- Run `pause`, then `step_frame` to advance. Compare `get_status` updates and inspect component state. Use `resume` when finished. These controls affect the live instance.
- Pass `simulate_input` a button event such as `{"kind":"key","control":"Space","x":1}` followed by the same event with `x` set to 0. Use `mouse` with `Left`, `gamepad` with `South`, `axis` with `LeftX` and a value in [-1,1], or `move`, `delta` and `wheel` with both coordinates. While paused, an input event requests an update. End sequences with `{"kind":"reset"}`. Input can trigger normal game side effects, including saves. Use disposable test data and restore your starting state.
- Check `list_render_targets` before requesting `capture_screenshot` with a `target`. The default is `window`. The result identifies the PNG path, dimensions, frame, target, world and Unix timestamp in milliseconds. MCP additionally returns an image block for PNG files up to 16 MiB. It checks the executable's capture directory, GUID filename and resolved handle path before reading. Screenshots persist under `Logs/Captures` beside the host. Review them for sensitive content before sharing.

## Scene cameras

Run `python Tools/live.py list_cameras '{"world":"host"}'` or select `guest` for an embedded game. Page with `offset` as for entities. The `primary` flag describes the authored component. You can select any listed GUID, including a secondary camera. For example, in PowerShell with a single active host and at least one camera, run

```powershell
$views = python Tools/live.py list_cameras | ConvertFrom-Json
@{target="camera"; camera=$views.cameras[0].guid; world="host"} |
    ConvertTo-Json -Compress | python Tools/live.py capture_screenshot -
```

This requests a new 1280 × 720 scene render before the next simulation update. The result includes the camera GUID and selected world. Both hosts and guest worlds reuse one private offscreen target. The call leaves the active camera selection, ordinary viewport targets and pointer projection alone. Scene-only renders use the mesh's base material on interactive displays and omit screen-space overlays. For the displayed interface use a retained document or output target. `Tools/check_live_cycle.py` exercises two different camera transforms in each world and rejects a non-camera GUID.

## MCP setup

The adapter runs over [MCP stdio](https://modelcontextprotocol.io/specification/2025-06-18/server/tools) and negotiates protocol revision 2025-06-18. Adjust the absolute path to your checkout and use a Python executable available to the client. Start only one server entry per client. It can discover hosts launched later.

In [Codex configuration](https://developers.openai.com/codex/mcp/) add this entry to `~/.codex/config.toml`.

```toml
[mcp_servers.retromodern]
command = "python"
args = ["C:/Users/User/Desktop/RetroModern/Tools/live.py", "mcp"]
```

In [Cursor MCP settings](https://cursor.com/docs/context/mcp) merge this server into `.cursor/mcp.json`.

```json
{
  "mcpServers": {
    "retromodern": {
      "command": "python",
      "args": ["C:/Users/User/Desktop/RetroModern/Tools/live.py", "mcp"]
    }
  }
}
```

Enable the server in the client, check the tool list and invoke `discover` and `get_status`. If several hosts are running, pass a numeric `pid` to each host tool. The adapter lists all supported tool schemas even without a connected instance. Only `get_capabilities` identifies what a particular engine build accepts.

Run `python Tools/check_live.py` for offline stdio checks. Add `--pid 1234` for a real host and `--capture` for inline window capture once it has presented a surface. Capability mismatches indicate differing adapter and engine versions. A missing endpoint can indicate Release, a startup error, an incompatible host version or a host that has exited. Check the engine log before launching a second instance.
