# Installing EssentialSounds Plugins

Each release provides **CLAP** (`.clap`) and **VST3** (`.vst3`) builds for **Windows x64** and **Linux x64**. Install whichever format your DAW prefers (or both).

---

## Windows x64

### 1. Extract the Archive

Unzip the downloaded `<Plugin>-<version>-win-x64.zip` file.

### 2. Copy the Plugin to Your System Folder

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

### 3. Verify Checksum (Optional)

v1 builds are not code-signed yet. Before installing, you can verify the archive against `SHA256SUMS.txt` from the GitHub Release:

```powershell
Get-FileHash .\<Plugin>-<version>-win-x64.zip -Algorithm SHA256
```

---

## Linux x64

### 1. Extract the Archive

```bash
tar -xzf <Plugin>-<version>-linux-x64.tar.gz
```

### 2. Copy the Plugin to Your Plugin Folder

For the current user (no `sudo` required):

- **CLAP:** Copy `<Plugin>.clap` into `~/.clap/`
- **VST3:** Copy the entire `<Plugin>.vst3` folder into `~/.vst3/`

```bash
mkdir -p ~/.clap ~/.vst3
cp -r <Plugin>.clap ~/.clap/
cp -r <Plugin>.vst3 ~/.vst3/
```

*(For system-wide installation, copy into `/usr/lib/clap/` and `/usr/lib/vst3/` instead.)*

### 3. Verify Checksum (Optional)

```bash
sha256sum -c SHA256SUMS.txt --ignore-missing
```

---

## Rescan in Your DAW

Open your DAW's plugin manager (e.g., FL Studio, Bitwig, Reaper, Ardour), rescan plugins, and search for **Chopper**, **Drummer**, or **E1073**.
