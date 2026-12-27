# Scripting API

Everything scripts can call. Engine functions live in the global `rm` table, grouped by area; types such as `Vec3` are globals. Names are camelCase for functions and properties and PascalCase for types. User guide: [User/Scripting](../../User/Scripting/README.md).

| Entry | What it covers |
|---|---|
| [Callbacks](Callbacks.md) | The functions a script defines and when they run |
| [rm.scene](Scene.md) | Objects, scenes, fog and presentation |
| [rm.screen](Screen.md) | Interactive RML documents on world meshes |
| [rm.guest, rm.host](Guest.md) | Running another project live inside a document image, its input and messages |
| [rm.save](Save.md) | Three local checkpoint slots |
| [rm.time](Time.md) | Frame time and total time |
| [rm.input](Input.md) | Keys and mouse |
| [rm.physics](Physics.md) | Rays, sphere casts and character control |
| [rm.audio](Audio.md) | Audio Sources, one-shot sounds and bus volumes |
| [rm.events](Events.md) | Named events between scripts |
| [rm.player](Player.md) | Finding the player and where it looks |
| [rm.interaction](Interaction.md) | What the player looks at and can use with E |
| [rm.log](Log.md) | Console messages at Info, Warning and Error level |
| [GameObject](GameObject.md) | An object: name, active, hierarchy, destroy, component properties |
| [Transform](Transform.md) | Position, rotation and scale of an object |
| [Vec3](Vec3.md) | A 3D vector |
| [Quat](Quat.md) | A rotation |

`print(...)` writes to the Console at the Info level; `rm.log` has all three levels. Objects are made with `rm.scene.create` and `object:clone`; see [rm.scene](Scene.md) and [GameObject](GameObject.md).

Conventions:

- The world is right-handed, Y up, and an object looks along its -Z. One unit is one metre. Rotations are quaternions; Euler angles are in degrees.
- A reference to an object holds its GUID. Using it after the object was destroyed raises the error `the object was destroyed`; check `object:isValid()` first when that can happen.
- A wrong argument (an unknown component, a value of the wrong type or outside its limits) raises a Lua error with a message that says what is wrong. An error that is not caught with `pcall` ends that object's script, as the user guide describes.
