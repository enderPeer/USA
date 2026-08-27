# UltimateSoulsAdvance — UE 5.8 C++ game project

The global rulebook at `~/.claude/CLAUDE.md` applies, including its "Host-native exception: Unreal Engine game development" — the UE toolchain lives on the Windows host; this is the named exception to the WSL-only-toolchains policy.

## Machine facts

- Engine: **UE 5.8** at `C:\Program Files\Epic Games\UE_5.8`
- Compiler: VS Community 2022 17.14, MSVC 14.44.35207, Windows SDK 10.0.26100.0 (verified complete; see the global CLAUDE.md inventory for the install story)
- No dev toolchains beyond that exist on the host, by policy. No Python, no Node. Git Bash is the agent shell; PowerShell for Windows-native work.

## Building (host-native, minimum priority, timed)

Editor-target build — the routine compile after C++ changes:

```powershell
$sw = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat' -ArgumentList 'UltimateSoulsAdvanceEditor','Win64','Development','-Project="C:\Users\Admin\dev\UltimateSoulsAdvance\UltimateSoulsAdvance.uproject"','-WaitMutex' -PriorityClass Idle -NoNewWindow -PassThru -Wait
$sw.Stop(); "BUILD exit=$($p.ExitCode) wall=$([int]$sw.Elapsed.TotalSeconds)s"
```

- `-PriorityClass Idle` is mandatory (builds-at-minimum-priority rule). The editor itself is interactive and is never deprioritized.
- Report the wall time of every build; an unreported duration is a process bug.
- With the editor open, prefer Live Coding (Ctrl+Alt+F11 in-editor, or the MCP Live Coding tool) for function-body changes; full Build.bat for new classes/headers/UPROPERTY changes.

## In-editor MCP server

- The editor (project plugins `ModelContextProtocol` + `AllToolsets`) serves MCP over HTTP at `http://127.0.0.1:8000/mcp`, loopback-only, no auth. `.mcp.json` in this repo points Claude Code at it.
- Server must be running before the Claude session starts, or the harness's connection fails and tools are absent for that whole session. In-editor console command: `ModelContextProtocol.StartServer`; better, enable Editor Preferences → Model Context Protocol → Auto Start Server.
- Tool surface is three meta-tools: `list_toolsets`, `describe_toolset`, `call_tool`. Registered toolsets (via AllToolsets) cover editor state/PIE, actors, assets, Blueprints, materials, Niagara, GAS, GameplayTags, StateTree/automation tests, PCG, logs, config settings.
- Fallback when native tools are absent: the server answers raw JSON-RPC over HTTP; initialize, capture the `Mcp-Session-Id` response header, send it on every subsequent call.

## Repo conventions

- LF + UTF-8 no BOM throughout (`.gitattributes` enforces; `core.autocrlf false`, `core.eol lf` set globally). Never let PowerShell 5.1 `>` redirection write into the repo (UTF-16); use `Set-Content -Encoding utf8` or Git Bash.
- UE build outputs (`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `.vs/`, `*.sln*`) are gitignored — never commit them.
- Backup: bare clone at `C:\Users\Admin\dev-bare\UltimateSoulsAdvance.git`. Refresh it after significant milestones (`git push` from this repo or re-clone).
- Public remote: `origin` = **https://github.com/enderPeer/USA** (public; master tracking, tags pushed). Credentials via Git Credential Manager (stored after the first-push OAuth). Push milestones to both origin and the dev-bare backup.
- The retired first-attempt project lives at `C:\Users\Admin\dev\UltimateSoul` (plain template, no MCP). It is dead; do not work there. Delete when the user confirms.

## Project state

- Created 2026-08-27 from the UE 5.8 multi-variant C++ template: `Source/UltimateSoulsAdvance/` contains base Character/GameMode/PlayerController/CameraManager plus `Variant_Horror/` and `Variant_Shooter/` (StateTree AI, weapons, UI) as reference material.
- Game direction: the user asked for a shooting weapon on the playable character; `Lvl_FirstPerson` now runs the Shooter variant (WorldSettings GameMode override → `BP_ShooterGameMode`, so the pawn is `BP_ShooterCharacter` with fire input and the bullet-counter HUD). Broader direction beyond that still unspecified — ask before shaping further combat/camera/character systems.
- Weapon setup: `BP_ShooterWeapon_Rifle` magazine 30, full-auto at 0.08 s refire, 3° hip spread, −0.25 recoil. A `BP_ShooterPickup` (label `Pickup_Rifle_SpawnWeapon`, DT_WeaponData row `Rifle`) sits ~200 uu in front of the PlayerStart — one step forward arms the player.
- Weapon-feel systems (C++ in `Variant_Shooter/`, added after the template import): aim-down-sights on `IA_Aim`/RMB (new asset + `IMC_Aiming`, FOV 90→55 and FP-FOV 70→50 interp, 0.55 look-sens scale, 0.2 spread scale while aiming); reload state machine on `AShooterWeapon` (auto-reload on empty, `ReloadTime` 2.2 s, `ReloadAnim` plays as a dynamic montage through the FP AnimBP's **"Arms" slot** — rifle uses `MM_Rifle_Reload`, pistol `MM_Pistol_Reload`, fallback is a procedural weapon dip); per-shot feedback (firing sound = the template SoundWave, muzzle point-light flash for the local player, `UShooterFireCameraShake` perlin kick — needs the `EngineCameras` module in Build.cs); `PlayFiringMontage` implemented (was a stub — montages now visibly play on the FP arms); bullet ballistics 24 000 uu/s with gravity 1.0 and 3 uu collision.
- Verified live via MCP-driven PIE: simulated viewport clicks fired real shots (ammo 30→0), auto-reload logged and refilled to 30. ADS verified by data-chain only (a click-tap is one frame — hold RMB in-game to see it).
- `CurrentBullets`/`bIsReloading`/`bIsAiming` are read-only instance UPROPERTYs — readable via MCP for verification, deliberately not writable.
- MCP server auto-start is now durable: `bAutoStartServer=True` in `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini` (plus the `-ModelContextProtocolStartServer` launch flag works). Before this, the server had to be started by hand each editor launch.
- Engine gotcha learned live: a pawn spawning already inside a pickup's sphere does NOT get a begin-overlap on this World Partition map (initial overlap recorded without dispatch) — pickups must be walked into, never placed under the PlayerStart. Weapon grants are C++-only (`AddWeaponClass` has no UFUNCTION markup); the pickup overlap is the sole data-only grant path.
- The template weapon system has no muzzle flash, impact FX, or firing sound wired (one unreferenced SoundWave exists under `/Game/Weapons/GrenadeLauncher/Audio`); adding those is open follow-up work.
- Skills/mana/health milestone (C++ in `Variant_Shooter/Skills/` + `UI/ShooterStatusUI`, uncommitted until user approval): 9 skill hotkeys on keys 1–9 (`IA_Skill_1..9` + `IMC_Skills` appended to `BP_ShooterPlayerController` defaultMappingContexts; `skillActions` filled on `BP_ShooterCharacter` CDO). Slot 1 `AShooterSkill_FireTornado` (mana 35, cast 1.2 s, cast anim `MM_ChargedAttack`, 12 dmg/0.5 s in 180 uu, travels 350 uu/s for 6 s), slot 2 `AShooterSkill_Meteor` (mana 50, cast 2.0 s, anim `MM_Attack_01`, falls onto the aim point with ceiling-clearance clamp, 65 dmg in 420 uu radius), slots 3–9 empty. Skill config lives on the skill class CDO (`ManaCost`/`CastTime`/`CastAnim`); mana spent at cast COMPLETION, reload mana (20, `ReloadManaCost` on the weapon) at reload START, with a RefireTimer retry loop so a mana-starved reload can't wedge the trigger (NPC `TryConsumeMana` returns true — infinite). MaxHP rebased 500→100; mana pool 100 with 8/s regen; radial skill damage is line-of-sight-gated. HUD: `UShooterStatusUI`, pure C++ WidgetTree build, polls the pawn in NativeTick (HP/MP bars bottom-left, 9-cell skill row bottom-center, cast bar with name+progress). Exec test hooks on the pawn: `CastSkill <1-9>`, `DebugDamageSelf <amt>`, `DebugSetMana <val>` (status-bar Cmd console reaches the PIE pawn; SlateInspector `PressKey` does NOT reach game input).
- Verified live: `CastSkill 1/2` via console → cast logs with exact 1.2 s / 2.0 s cast times, mana 100→50→regen at 8/s confirmed by timed instance reads, HUD confirmed rendering via Slate snapshot (HP 100/100, MP, skill row). Player-side reload-mana refusal verified by review/build only. KNOWN DUPLICATE: the template `UI_ShooterBulletCounter` WBP draws its own life bar (top-left) alongside the new HP bar — decide an owner and remove one.
- MCP quirks this session: `toolset_name` needs the full dotted registry name (`EditorToolset.EditorAppToolset` — short names no longer resolve); `set_properties` takes `values` as a JSON *string*, `list/get_properties` take `instance`; `save_assets` takes `asset_paths`. Editor close is host-side PowerShell `(Get-Process UnrealEditor).CloseMainWindow()`.
