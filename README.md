# Cry of Fear Co-op Mods

Eight mods for **Cry of Fear** co-op by Angel (Chile). Each one works on its own; install as many as you like, or get the Complete Pack.

| # | Mod | What it does | Download |
|---|-----|--------------|----------|
| 1 | Better Servers | In-game online server browser (map, players, lock, connection bars). No port forwarding. | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/CoF_Better_Servers_v1.1.0.zip) |
| 2 | Steam Link | Invite Steam friends from the co-op lobby; in-game "X invites you" with ACCEPT. | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/CoF_Steam_Link_Join_and_Invite_v1.1.0.zip) |
| 3 | Item Glow | Soft glow over ammo, syringes, weapons and items on the ground. | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/CoF_Item_Glow_v1.1.0.zip) |
| 4 | Co-op Bots | Bots that follow, loot, fight and revive. Add/remove them from the lobby. | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/CoF_Co-op_Bots_v1.1.0.zip) |
| 6 | Friendly Fire | Your shots hurt teammates (never below 1 HP from a teammate). | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/CoF_Friendly_Fire_v1.1.0.zip) |
| 7 | More Stamina | Run longer before getting tired. | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/CoF_More_Stamina_v1.1.0.zip) |
| 8 | New Menu & Launcher | Redesigned menu, launcher and options in 7 languages. | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/CoF_New_Menu_and_Launcher_7_languages_v1.1.0.zip) |
| 9 | Complete Pack | All of the above. | [zip](https://github.com/gitAngelHub123/CryOfFear-Coop-Mods/releases/download/v1.1.0/Cry_of_Fear_Co-op_Complete_Pack_v1.1.0.zip) |

**Downloads:** click the *zip* link of the mod you want in the table above (or see *Releases*). You only need that one zip.

**Install (e.g. only Steam Link):**
1. Close Cry of Fear.
2. Download its zip from the table and extract the whole zip anywhere.
3. Run `Install.exe` (it finds the game; if not, it asks for the folder).
4. Play from Steam. To add another mod later, do the same with its zip.

**Uninstall:** run `Uninstall.exe` from that mod's folder (only that mod is removed, original files restored).

No game files are distributed: the changes to the game's own DLLs are applied as small byte patches
(`instalador/parche_*.txt`) to the player's own files, after checking the exact version.

Each folder has the source of its mod in `src/`. Built with MinGW (i686) and Metamod-P; launcher and installer in C# (.NET 3.5/4).

### Third-party components
- **Metamod-P** v1.21p109 (GPL): official Windows build from [Bots-United/metamod-p](https://github.com/Bots-United/metamod-p/releases/tag/v1.21p109), unmodified. Source code is available there.
- **Steamworks API** (`steam_api64.dll`) by Valve, redistributed under the Steamworks SDK terms.

Executables are built with MinGW (i686/x86_64) and include version information (`instalador/recursos/*.rc`).

## What's new in 1.1.0
- **Launcher: Story / Co-op mode.** Story starts the game without Metamod (exactly like the original); Co-op loads Metamod and the plugins. The 3D menu changes per mode (Story: New game, Load, Custom campaigns, Unlockables, Extras, Options; Co-op: Create game, Join game, Options).
- **Story mode fixed with Metamod:** savegames no longer break (immortal enemies, items you could not pick up).
- **Co-op toggles in game** (Options > Advanced): bots, stamina, item glow, friendly fire, applied instantly.
- **Ghost rooms fixed:** rooms close when the host leaves to the menu, so joining no longer loops forever.
- **Lower ping:** Steam now tries a direct connection between players first, relay only as fallback.
- **Crash fixed** (SZ_GetSpace) when bots were removed in the lobby before starting.
- Double Ammo was discontinued and removed from the Complete Pack.
- Installer and launcher rewritten so antivirus scanners do not flag them (0 detections on VirusTotal).
