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
- The retired first-attempt project lives at `C:\Users\Admin\dev\UltimateSoul` (plain template, no MCP). It is dead; do not work there. Delete when the user confirms.

## Project state

- Created 2026-08-27 from the UE 5.8 multi-variant C++ template: `Source/UltimateSoulsAdvance/` contains base Character/GameMode/PlayerController/CameraManager plus `Variant_Horror/` and `Variant_Shooter/` (StateTree AI, weapons, UI) as reference material.
- Game direction: not yet specified beyond the name suggesting a souls-like. Ask the user before shaping combat/camera/character systems.
