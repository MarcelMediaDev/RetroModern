# rm.save

Use three per-user project slots. Write a nonempty string of at most 65,536 bytes. The host controls all filenames. Reads and writes are synchronous, so keep them at checkpoints.

- `rm.save.read(slot)` returns the stored string, an empty string for a missing slot or nil for an invalid slot, empty file, oversized file or read failure.
- `rm.save.write(slot, data)` returns true after atomic replacement and false on failure. Slot numbers run from 1 through 3.

- `rm.save.erase(slot, expected)` checks the nonempty record against the current bytes before removing that slot. It returns false on mismatch, invalid or missing slots and I/O failure. Keep the original bytes while the player considers the confirmation. For example, call `local cleared = rm.save.erase(self.slot, self.previewData)` only after the player confirms. A read followed by removal does not lock out another process.

On Windows the default folder is `%LOCALAPPDATA%/RetroModern/Saves/<project-key>/`. The key is a hash of the canonical project root. Moving the folder changes the key. Editor Play and the runtime share saves for the same checkout. Tests can supply an absolute directory in ScriptServices.

Game scripts own versioning and validation. Check the version before writing over an existing record.
