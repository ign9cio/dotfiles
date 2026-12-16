---
name: monitor-setup
description: Arrange, scale, rotate or mirror screens; fix missing displays, refresh rates, docking, projector output, workspace placement and laptop lid close, reopen or suspend behavior on Fuji and Hyprland.
---

# Set up screens and laptop lids

1. Identify the desktop owner, machine and compositor instance. From a remote
   shell use `hyprctl instances -j` and select the confirmed instance with
   `hyprctl -i INSTANCE …`. Never assume instance 0. Check `hyprctl version`,
   `hyprctl -j monitors all`, `hyprctl -j workspaces` and `hyprctl configerrors`.
   Summarize actual screens by size/model, position, scale, refresh and workspace.
   Omit serial numbers. Distinguish **disconnected**, **disabled**, **asleep**
   and **connected but blank**. Compare `/sys/class/drm/card*-*/status` if
   absent. Check cable, port, dock and GPU driver before inventing a mode.
2. Ask only for missing physical details: which screen is left/above, where
   apps should open, whether to extend or mirror, and what to do on unplug.
   For “make it bigger”, distinguish one app's zoom, Fuji interface font and
   whole-display scale. For “primary”, ask whether they mean focus, workspace
   placement or a specific app. Sketch a small layout with screen names.
3. Follow [layout and recovery](references/layout.md) for output changes and
   [lid policy](references/lid.md) for clamshell use. Lid power policy and
   disabling a panel are separate. Do not change both just to fix one.
4. Recheck active outputs, workspace placement and errors. Ask the user to
   confirm pointer travel, legibility and the physical transitions they requested.
   Report tested vs untested states and a concrete rollback. Never claim docking
   or suspend passed based on configuration alone.
