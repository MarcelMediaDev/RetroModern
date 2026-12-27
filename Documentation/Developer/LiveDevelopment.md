# Live development

## Start here

1. Run `python Tools/live.py discover`. Reuse the intended Debug or Dev process. Select a PID explicitly if there are several.
2. Run `python Tools/live.py --pid 1234 get_status` and `get_capabilities`, replacing 1234 with the PID. See [Developer Bridge](DeveloperBridge.md) for CLI, MCP and trust boundaries.
3. Save an edit. Debug and Dev watch the shader root and open project recursively. Left Shift + F11 toggles automatic checks. Left Shift + F12 checks both roots immediately. A manual check compares current content with loaded inputs.
4. Inspect `get_reload_history` for operation ID, scope, applied count, failure count and duration. Automatic mode may have already consumed a change. For deterministic tests, disable it **before** editing, request `reload_all_changed`, inspect the reply and restore the previous mode. An empty or zero-applied batch does not establish a successful edit.
5. Inspect `get_errors` and behavior in the running host. For a visual change use `list_render_targets` and `capture_screenshot`. A document must have rendered before it can be captured.
6. Rebuild and restart for native changes. Release omits the developer endpoint, automatic live scheduler and input injection. Release Editor still has its normal asset refresh.

## What can change

| Owner | Commit and recovery policy |
| --- | --- |
| [Renderer](Renderer.md) | Checks stage and include fingerprints, including previously unreadable files. A successful shader replaces the existing program. Failed builds keep the last working program. Different shaders commit independently. |
| [Scripting](Scripting.md) | A direct edit stages the affected behavior. Shared require caches conservatively invalidate the script world. Detached plain state migrates before the swap. See [callbacks](../Scripting/API/Callbacks.md). Cycles and shared references within one instance survive. Engine references are reattached after validation. Redeclare subscriptions in onAfterReload and explicitly mark replaceable jobs with reloadTransient. The engine cannot move a suspended call stack into changed code. The Editor Reload Scripts button still recreates the script world. |
| Definition tables | Loaded `Scripts/Lua/Definitions/*.lua` modules may return a flat table of finite numbers, strings and booleans. Use string keys and validate ranges with assertions. The entire definition batch must retain keys and types. Keep a reference to the table and read fields when using them. Copied scalar values do not change. Edit definitions separately from behavior migrations. |
| [World screens](UI.md) | RmlUi stages documents against the existing contexts. Style-only edits keep the document. Layout edits preserve the live content subtree. Missing content, failed dependencies or validation warnings reject a candidate. The desktop watches templateRevision and rereads validated HTML fragments. The font provider rebuilds from replacement TTF/OTF files and can restore retained bytes on failure. Removing a registered font rejects the batch. |
| [Assets](Assets.md) | Editor imports through AssetDatabase. Runtime checks resident resources and project preset changes while preserving sidecars. Newly introduced resources or changed model topology can require reopening. Debug and Dev also check Windows change time and file identity. Mesh, texture and material uploads from one imported asset commit together. Failed GPU uploads restore that asset’s earlier slots. Separate assets commit independently. |

## Scheduling and lifetime

Application owns a shader watch and at most one project watch. Closing or switching the project joins the old worker. Each worker uses Windows recursive change notifications for creation, writes, rename and deletion. It rearms before publishing a dirty flag, reconciles after startup and retries a failed watch about twice per second. The worker never accesses Lua, ECS or GPU objects.

The frame thread coalesces bursts after 150 ms of observed quiet. Automatic checks run between update and rendering. Explicit bridge checks run before simulation at command dispatch. Project checks visit the current host and any guest. A change during a build remains pending. Scope-specific project commands currently check **all** changed project inputs. History retains 64 checks. Log access retains 128 recent entries. Application logs use the executable's Logs folder.

A busy tree can delay automatic checks. Notifications identify a subtree, so owners still scan dependencies synchronously. Reading, compilation, imports and requested PNG encoding can cost frame time. Timing is reported per check and the renderer exposes its own statistics. ProjectWorld includes imports in its runtime work counters. No atomic transaction spans unrelated owners. Restore the source and reload to undo an edit. If a root is moved, reopen the project.

## Repeatable verification

Build the Debug hosts and run `python -B Tools/check_live_cycle.py` from the repository root. The test creates a private Runtime copy and a host and guest based on Sandbox under Build. It keeps logs and PNGs for review, checks MCP over stdio, inspects a live component, compares captures across an RCSS edit, replaces RML and Lua, captures two cameras in each world, repeats 384 replacements with an active event subscription, samples process private memory, Windows handle count and collected Lua heap every 64 replacements, checks reported GPU buffer and texture sizes, simulates input while paused and verifies a single callback and clean diagnostics. The process exits after its profiling run. It leaves the original Sandbox project unchanged.

The cycle test uses the 128th reload as a warm baseline. It flags growth beyond 16 MiB private commit, eight Windows handles or 32 KiB of Lua memory in the final two samples. It checks exact renderer totals and counts one event per input. These thresholds are regression signals. They cannot exclude smaller leaks, allocator caching or driver-side retention.

Run `python -B Tools/check_live_screen.py` to render a copied desktop fragment, reject an incompatible placeholder, exchange regular and bold font bytes, reject a broken font and compare the restored pixels. The rejected font intentionally produces error logs.

Run `python -B Tools/check_live_match.py` for an isolated High Street guest. The copy under Build brings the first wave forward and logs samples after HUD updates. The test checks a cooldown edit, deliberately breaks Combat.lua, then repairs it and edits the camera and HUD under automatic reload. Expect one Lua rejection. The clock and lead minion must advance through the edits while gold stays unchanged. Guest screenshots are saved under Logs/Captures in the copy.

Use `python -B Tools/check_developer_pipe.py 1234` on an idle test instance to exercise malformed frames and reconnects. Use `python -B Tools/check_live.py --pid 1234 --capture` for the adapter and inline image path.

## Remaining boundaries

The bridge exposes only advertised operations. There is no arbitrary command evaluator, persistent property editing, in-memory rollback stack, or general virtual application registry. Capture can use retained targets or render an existing scene camera into one reusable 1280 by 720 view. Camera renders omit overlays and use base materials on interactive screens. Capture document slots separately to inspect their content. Input reaches the normal game snapshot. It cannot drive native dialogs or the Editor's ImGui controls. Use a disposable project for tests that can trigger saves. The dedicated Editor panel and broader stress and security work belong to Phase 7.
