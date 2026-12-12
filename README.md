# Interwebz CS:GO (fixed)

Interwebz CS:GO base with local configs, `-insecure` bypass, and AntiDLL-friendly game events.

## Changes

### Config system
- Save/load uses local `configs\*.cfg` next to the DLL (`[varN]=value` per line)
- Cloud-format files in the DLL folder still load if present
- Missing keys on load are skipped (no longer zero everything)

## Insecure bypass
- Always on: MinHook on `engine.dll` `Host_IsSecureServerAllowed` (delusional-fix / UC 487890)
- Launch with `-insecure`, then you can join VAC-secure servers

## Game events (AntiDLL)
- **No** `AddListener` registration (avoids listener-list scans)
- MinHook on `IGameEventManager` vfunc 9 (`FireEvent`) forwards to existing `FireGameEvent` handler
- 
## Credits
- Original [Interwebz base](https://github.com/mr-nv/interwebz-csgo) (rifk kolo & gt3x)
- Insecure bypass + FireEvent hook pattern from [delusional-fix](https://github.com/remelt/delusional-fix/)
- AntiDLL context: [JDW1337/AntiDLL](https://github.com/JDW1337/AntiDLL)
