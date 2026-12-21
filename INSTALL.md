# Installing EssentialSounds Plugins (Windows x64)

Each release archive contains both **CLAP** (`.clap`) and **VST3** (`.vst3`) builds. Install whichever format your DAW prefers (or both).

## 1. Extract the Archive

Unzip the downloaded `<Plugin>-<version>-win-x64.zip` file.

## 2. Copy the Plugin to Your System Folder

You may need Administrator permission to copy into `C:\Program Files\Common Files\`.

- **CLAP:** Copy `<Plugin>.clap` into:
  ```text
  C:\Program Files\Common Files\CLAP\
  ```
- **VST3:** Copy the entire `<Plugin>.vst3` folder into:
  ```text
  C:\Program Files\Common Files\VST3\
  ```

> **Note:** On Windows, `.vst3` is a folder bundle—copy the whole `<Plugin>.vst3` directory, not just the file inside it.

## 3. Rescan in Your DAW (FL Studio)

1. Open FL Studio and go to **Options -> Manage plugins**.
2. Click **Find installed plugins**.
3. Search for **Chopper** or **Drummer** and load it onto a channel.

## Unsigned Binaries

v1 builds are not code-signed yet. If Windows SmartScreen or your DAW warns about an unrecognized publisher, verify the downloaded archive against the `SHA256SUMS.txt` file attached to the GitHub Release before installing:

```powershell
Get-FileHash .\<Plugin>-<version>-win-x64.zip -Algorithm SHA256
```
