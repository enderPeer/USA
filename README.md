# UltimateSoulsAdvance

A first-person action prototype built with **Unreal Engine 5.8** (C++): shooter combat with souls-flavored spellcasting, a hub-and-arena game loop, and telegraphed melee enemies.

## The game loop

You spawn in a **hub room**. A glowing teleporter pad sends you to the **battle arena**, where a rifle pickup waits one step ahead and a spawner keeps up to two **Black Knights** alive — sword-carrying enemies that chase you, wind up a clearly telegraphed attack (red glow), and strike. If you die, you respawn back in the hub and can jump in again.

## Features

- **Weapon combat** — full-auto rifle (30-round magazine), aim-down-sights zoom on right-click, recoil and camera kick, per-shot sound and muzzle flash, projectile ballistics with gravity
- **Spell casting on hotkeys 1–9** — slot 1: **Fire Tornado** (traveling burning vortex), slot 2: **Meteor** (falls from the sky onto your aim point); each spell has a mana cost, a cast time, and a casting animation on the first-person arms; slots 3–9 are wired and waiting for future skills
- **Mana pool** — 100 mana with passive regeneration; spells *and* magazine reloads consume mana (a mana-starved reload retries automatically once regeneration catches up)
- **Health & HUD** — 100 HP, with a C++-built HUD showing health bar, mana bar, cast bar, and the nine skill slots
- **Black Knight** — black-tinted knight with a sword, straight-line chase AI, 0.9 s telegraphed wind-up, line-of-sight-checked melee strikes, ragdoll death; leashed to the arena so the hub stays safe
- **Auto-reload** — empty magazine reloads by itself, animated on the first-person arms

## Controls

| Input | Action |
|---|---|
| WASD + mouse | Move / look |
| Space | Jump |
| Left mouse | Fire |
| Right mouse (hold) | Aim down sights |
| 1 | Cast Fire Tornado |
| 2 | Cast Meteor |
| 3–9 | Reserved skill slots |

## Getting started

Requirements:

- **Unreal Engine 5.8** (Epic Games Launcher)
- **Visual Studio 2022** with the *Desktop development with C++* and *Game development with C++* workloads

Clone the repository, right-click `UltimateSoulsAdvance.uproject` → *Generate Visual Studio project files*, then either open the `.uproject` directly (the editor offers to compile) or build the `UltimateSoulsAdvanceEditor` target from Visual Studio. The playable map is `Content/FirstPerson/Lvl_FirstPerson`.

## Project layout

| Path | Contents |
|---|---|
| `Source/UltimateSoulsAdvance/` | Base character / game framework C++ |
| `Source/.../Variant_Shooter/` | Shooter gameplay: character, weapons, projectiles, teleporter pad, HUD |
| `Source/.../Variant_Shooter/Skills/` | Spell system: skill base class, Fire Tornado, Meteor |
| `Source/.../Variant_Shooter/Enemies/` | Black Knight, its AI controller, and the spawner |
| `Content/Variant_Shooter/` | Blueprints, input assets, UI, enemy materials |
| `Content/FirstPerson/` | The playable map and first-person arms |

## Development

The gameplay systems are developed AI-assisted: Claude drives the Unreal Editor through an in-editor MCP server for level wiring and live verification, and every C++ milestone passes an adversarial multi-agent code review before it lands.

## Content notice

This project contains Unreal Engine template content (mannequin meshes, animations, starter assets) © Epic Games, Inc., distributed under the [Unreal Engine EULA](https://www.unrealengine.com/eula) — usable only by Unreal Engine licensees.
