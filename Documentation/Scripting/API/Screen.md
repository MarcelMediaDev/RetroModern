# rm.screen

Place local .rml documents under the project's Interfaces directory. Put .ttf or .otf files directly in Interfaces/Fonts. Link RCSS relative to the document. Give the body one permanent element with id="content". Here is an example for Interfaces/Receiver/index.rml and a MeshRenderer with UVs spanning the glass.

```xml
<rml>
  <head><title>Receiver</title></head>
  <body style="font-family: Lato"><div id="content" /></body>
</rml>
```

```lua
local Receiver = {}

function Receiver:onStart()
    local glass = self.gameObject
    assert(rm.screen.open(glass, "Receiver/index.rml", 640, 360))
    assert(rm.screen.show(glass, '<div data-action="answer" style="display:block">Answer</div>'))
    rm.screen.focus(glass, true)
end

function Receiver:onUpdate(dt)
    local x, y, pressed, action = rm.screen.input(self.gameObject)
    if pressed and action == "answer" then
        rm.screen.show(self.gameObject, "<div>Connected</div>")
        rm.screen.focus(self.gameObject, false)
    end
end

return Receiver
```

- `open(object, path, width, height)` registers a relative .rml path and 1 to 2048 pixels per axis. Returns true on acceptance. A repeated identical registration succeeds. The host and its running guest can register up to eight surfaces in total. Rendering loads documents lazily and logs missing files or a missing content element.
- `templateRevision()` is available in Debug and Dev. It returns the revision of validated HTML fragments for the current screen session. Re-read cached strings once per revision and redraw from the current application state. In Release the example uses zero and reads once.

```lua
return {onUpdate=function(self)
    local version = rm.screen.templateRevision and rm.screen.templateRevision() or 0
    if self.version ~= version then
        self.toolbar = rm.screen.template("toolbar.html")
        self.version = version
        print(self.toolbar)
    end
end}
```

- `template(path)` returns a local .html fragment from Interfaces or an empty string on failure. Read at initialisation and keep it for the scene. The limit is 256 KiB. For example, `local toolbar = rm.screen.template("Desktop/toolbar.html")` followed by `rm.screen.show(glass, toolbar)` displays static controls. Use RmlUi-compatible markup, quote attributes and close image tags. Fragments inherit the containing document’s stylesheet and image paths. Link .css using type="text/rcss". Only RmlUi syntax is supported.
- `show(object, markup)` replaces the inner RML on change. Returns false for an unknown surface or markup over 256 KiB. Escape literal text before inserting it.
- `place(object, id, x, y, scaleX, scaleY)` moves and scales an element inside the screen without rebuilding the document. Set `transform-origin: 0% 0%` on elements positioned from their top left. For example, `rm.screen.place(glass, "window", 140, 80, 0.75, 0.75)` places a window with a zero layout offset at (140, 80). Call after `show` when replacing the markup. The transform persists until replacement. Up to 32 IDs may be queued per screen per frame. The last call for an ID wins. Returns false for invalid values or full queues. IDs missing at render time are ignored.
- `focus(object, enabled)` transfers pointer input to one mesh. Use `rm.scene.captureMouse(false)` for the pointer. Handle keyboard and controller through regular input bindings.
- `input(object)` returns x, y, the left press edge and the nearest ancestor data-action. Coordinates start at the upper left. Misses return -1, -1. No action returns an empty string. Picking uses indexed meshes with up to 4096 vertices.

Ship the Interfaces folder with the game. All pages and fonts are local.

### Scrolling a clipped element

Give the viewport a fixed height, an ID and `overflow: hidden`. Pass its ID, vertical delta in document pixels, a reset flag and the optional target ID as a string. Use an empty string for ordinary scrolling.

```lua
rm.screen.scroll(glass, "articles", 120, false, "")       -- move down
rm.screen.scroll(glass, "articles", 0, false, "story7")  -- bring a descendant into view
rm.screen.scroll(glass, "articles", 0, true, "")         -- new page
```

One viewport position per screen survives markup replacement. A changed ID starts at the top. Layout clamps the result to the actual content. Missing elements are ignored. An invalid screen, empty viewport ID, ID longer than 64 bytes or nonfinite delta returns false.

### Guest view

`<img src="guest.view"/>` shows the latest frame of the guest project started with [rm.guest](Guest.md), opaque and 1014 × 570. It shows nothing while no guest runs. Documents showing it redraw each frame the guest renders.

### Local video

Place `<img src="player.video" style="width:320px; height:180px;"/>` in a focused document. Call `rm.screen.video(path, seconds, playing, gain)` once per update while that player is visible. The return value is zero while loading, the duration in seconds once ready or a negative value for an invalid request or failed clip. Show a poster until ready. One stream is shared across the world's displays.

```lua
-- Keep these variables between updates. Assign a new position to seek.
local position, playing = 0, true
local function updatePlayer(dt)
    local duration = rm.screen.video("Films/example.avi", position, playing, 0.75)
    if duration > 0 and playing then
        position = math.min(duration, position + dt)
        if position >= duration then playing = false end
    end
    return duration
end
```

The volume range is 0 to 1 on the Effects bus. Passing false holds the requested picture silently. Leaving the page and ceasing calls stops sound on the next audio update. The mixer corrects drift beyond 85 ms. Keep the document mounted during playback. Its texture updates independently of markup changes.

Use a relative `.avi` path under Interfaces. Supply 320 x 180 Motion JPEG at 20 fps and 24 kHz mono signed 16-bit PCM, 1,200 samples per frame. Each clip is limited to 600 frames and 8 MiB, whichever comes first. Prepare source audio and video of equal duration. This example uses eight seconds from a source that contains both tracks.

```sh
ffmpeg -i source.mp4 -map 0:v:0 -map 0:a:0 -t 8 -vf "fps=20,scale=320:180,format=yuvj420p" -c:v mjpeg -q:v 4 -c:a pcm_s16le -ar 24000 -ac 1 Interfaces/Films/example.avi
```
