---
name: system-maintenance
description: Safely update Arch and AUR packages, assess restart needs, explain disk usage, reclaim storage, plan backups and verify restores. Use sync-setup for dotfiles updates.
---

# Maintain the machine

Separate an inspection from a requested change. Identify host, available
space, current work, recovery options and remote dependencies. Explain what
will stop or be removed. Record a baseline and measure again after each step.

## Updates

Check Arch news at https://archlinux.org/news/ for manual interventions
since the last upgrade in `/var/log/pacman.log`. Check free space on root
and boot, mounted boot filesystems and `systemctl --failed`. Use `checkupdates`
when available for a preview (exit 2 can mean no pending updates).
`pacman -Qu` alone uses local metadata. Do not run `pacman -Sy` alone.

For an approved full upgrade use `sudo pacman -Syu` interactively. Inspect
conflicts, replacements and hooks. Do not force overwrites, disable signature
checks or delete a busy lock. Check `pacman -Qm` separately: foreign packages
aren't all AUR packages. Review changed build files and rebuild affected
packages as a normal user with the installed tools. Inspect `.pacnew` files
with `pacdiff` if available; merge selectively. Verify services, desktop
and any kernel/graphics hooks. Compare `uname -r` with installed module
trees. Recommend a planned reboot when necessary; don't initiate one remotely
without the user's agreement and a way back in.

## Space and backups

- Start with `df -h`, `df -i`, `journalctl --disk-usage` and bounded `du -x`
  on likely directories. For Docker use `docker system df`. Separate caches,
  logs, snapshots, open deleted files, container volumes and personal data.
  Show the largest useful categories and likely savings before deletion.
  Prefer a preview like `paccache -d -k 3`. Keep rollback versions. Orphans
  from `pacman -Qdt` are candidates to review, not a deletion list. Never
  blanket-prune volumes, histories or home directories. Recheck freed space.
- For backups agree on files, destination, encryption, frequency and retention.
  Verify the destination really is mounted and separate from the source.
  Include local overrides and uncommitted work; linked dotfiles alone aren't
  a backup. Use the user's existing backup tool and its preview where possible.
  For active databases use a supported consistent export. Keep credentials
  private. Verify a sample restore into an empty temporary directory and
  compare content and permissions before declaring success. Restore separately
  and preserve newer files unless explicit replacement was requested.
