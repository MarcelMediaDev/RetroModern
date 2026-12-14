# Visual scripting (developer notes)

Visual scripting is a second way to write the `Script` component's file, not a second runtime: a `.rmgraph` is compiled to Lua text and loaded by the same `ScriptSandbox` as a hand-written `.lua`. There is one VM, one callback model and one `rm` API.

## Pieces

- `Engine/Scripting/VisualGraph.h`: the data. `VisualGraph { variables, nodes, links }`; `GraphNode { id, kind, x, y, values }`; `GraphLink { fromNode, fromPin, toNode, toPin }`; `GraphValue = variant<double, bool, string>`. Pins are named by string, so a saved graph survives pin reordering. All types compare with `==` (the editor's dirty check and the tests use it).
- `Engine/Scripting/VisualGraphNodes.{h,cpp}`: the node registry. `nodeKinds()` and `findNodeKind(id)` return `NodeKind { id, title, category, help, role, inputs, outputs, settings, callback, arguments, emit }`. A kind says what its pins are (`PinSpec`: type, literal default, or a raw Lua fallback), which settings it has (`SettingSpec`: choice, text, variable) and how to write Lua (`emit`, which gets a `NodeEmit` with the Lua of its inputs and settings). Roles decide how the compiler chains a node: `Event`, `Action`, `Pure` (a value, written inline where it is used), `Branch`, `Sequence`, `ForLoop`, `WhileLoop`. **Adding a node = adding one entry**; the editor menu, the compiler and the tests ("every node kind makes Lua that loads") pick it up.
- `Engine/Scripting/VisualGraphCompiler.{h,cpp}`: `compileGraph(graph)` returns `GraphCompilation { lua, problems }`; `describeProblems` writes them for people ("Branch (#3): ..."). It checks variables, node ids, kinds, settings, link pins (existence, flow against value), one link per value input, one link per flow output, circles of flow and of values, and caps the output at 4000 statements. A graph with any problem has no Lua.
- `Engine/Serialization/VisualGraphSerializer.{h,cpp}`: `rm.graph` version 1 (`serializeGraph`, `deserializeGraph`, `saveGraph`, `loadGraph`). Errors carry a JSON path ("source: /data/nodes/0/id: ..."). Versions go through the shared `detail::FileFormat` rules (newer files are refused); an unknown node kind loads and is reported by the compiler as a problem, so a graph from a newer build is kept intact.
- `Engine/Scripting/ScriptSandbox.cpp`: `resolveScriptPath` accepts `.lua` and `.rmgraph`; `run()` turns `.rmgraph` text into Lua with `luaOfGraph` before `m_lua.load`. A graph with problems fails to load with the problem list, so the instance is disabled like any other script that fails to load, once. `readScriptInfo` goes through the same path, so the Inspector shows a graph's variables as settings.
- Editor: `Editor/Panels/GraphPanel` (the dockable "Visual Script" window: open file, dirty state, undo and redo by snapshot (100 steps), Variables tab, Lua / Problems tab, Save) and `Editor/Panels/GraphCanvas` (all use of imgui-node-editor: drawing, linking, deleting, the add menu). `ScriptDrawer` lists both extensions, makes **New Visual Script...** and **Edit Visual Script** (through `EditorContext::graphToOpen`). `EditorApplication` saves an edited graph before Play and Reload Scripts and shuts the panel down before the ImGui context.

## Generated Lua

```lua
-- Written from a visual script. Change the graph, not this file.
local function _text(value) ... end        -- how Print and Join Text show numbers
local Script = { properties = { ["speed"] = 1 } }
function Script:onStart()
    local _v = {}
    -- On Start #1
    print(_text("Hello"))  -- Print #2
end
return Script
```

- One method per event kind that is used; several nodes of one kind are merged in node-id order.
- Event arguments (`dt`, `other`, `interactor`) and the outputs of action nodes (a For Loop's `index`, Clone Object's new object) are stored in the callback's `_v` table as `_v.n<node>_<pin>`; pure nodes are written inline where they are used.
- Every statement ends with `-- Title #id`, so a Lua error's line number leads back to a node in the Lua tab.
- Object method calls wrap the object in parentheses (`(obj):clone(...)`), because a default can be `nil`, and a statement that starts with `(` is preceded by `;`.
- Text and variable names are written as quoted Lua strings (`quote` in the compiler), and variables as `["name"]` keys, so any name works.

## Canvas notes (imgui-node-editor)

- The library keeps node positions itself. `GraphCanvas` sets a node's position once (when first seen, `m_placed`), reads positions back every frame and records a move as one undo step when a drag ends. Edits (add, delete, link) are collected during the frame and applied after `ed::End()`.
- The canvas moves `io.MousePos` into canvas space between `ed::Begin` and `ed::Suspend`; read the mouse only after `Suspend`, then convert with `ed::ScreenToCanvas`.
- Pin ids are `node * 256 + (output ? 128 : 0) + index`; link ids are the link's list index plus one. `SettingsFile` is null: the library saves nothing; positions live in the `.rmgraph`.

## Limitations

- No custom functions, waits or timers, graph-to-graph events, comments or node groups, copy and paste, or multi-graph editing.
- A graph is one script for one object; the standalone development player runs them with `--project`.
- The canvas is unit-tested only through the model, compiler and serializer; drawing, dragging and linking are checked by hand.
- Tests: `Tests/Unit/Scripting/VisualGraphTests.cpp` (registry, every kind compiles to loadable Lua, serialization and damaged files, problem detection, running graphs through `ScriptStage`).
