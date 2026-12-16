#!/usr/bin/env python3
"""Read-only inventory and deterministic GPT plans shared by both installers."""
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


GIB = 1024**3
MIB = 1024**2
ESP = "C12A7328-F81F-11D2-BA4B-00A0C93EC93B"
LINUX = "0FC63DAF-8483-4772-8E79-3D69D8477DE4"
SWAP = "0657FD6D-A4AB-43C4-84E5-0933C84B4F4F"


def check(ok, message):
    if not ok:
        raise ValueError(message)


def output(*args):
    return subprocess.check_output(args, text=True)


def reason(d):
    if not re.fullmatch(r"/dev/((sd|vd|xvd)[a-z]+|nvme[0-9]+n[0-9]+|mmcblk[0-9]+)", d["path"]):
        return "Unsupported device"
    if d["ro"] is not False or not d["disk-seq"]:
        return "Read-only or missing drive identity"
    if d["tran"] == "usb" or d["rm"] or d["fstype"] == "iso9660":
        return "USB, removable or installation media"
    if d["size"] < 16 * GIB or d["log-sec"] not in (512, 4096):
        return "Requires 16 GiB and 512 or 4096 byte sectors"
    for node in [d, *d.get("children", [])]:
        if any(node["mountpoints"] or []):
            return "Mounted or active swap"
        if node is not d and (node["type"] != "part" or node.get("children") or node["ro"]):
            return "Active or protected partitions"
        if node["fstype"] in ("linux_raid_member", "LVM2_member", "zfs_member", "iso9660"):
            return "Member of a storage pool"
    return ""


def inventory():
    cols = ("PATH,TYPE,RO,RM,SIZE,DISK-SEQ,MODEL,SERIAL,TRAN,LOG-SEC,PTTYPE,"
            "FSTYPE,UUID,PARTN,PARTUUID,MOUNTPOINTS")
    for disk in json.loads(output("lsblk", "--tree", "-Jb", "-o", cols))["blockdevices"]:
        if disk["type"] == "disk" and not disk["path"].startswith("/dev/zram"):
            yield disk


def identity(d):
    digest = hashlib.sha256(json.dumps(d, sort_keys=True).encode()).hexdigest()
    return f"{d['path']}:{d['disk-seq']}:{digest}"


def describe(d):
    text = (f"{d['path']} · {d['size']/GIB:.1f} GiB · {d['model'] or 'Disk'} · "
            f"{d['tran'] or 'internal'} · {d['pttype'] or 'raw'} · {d['serial'] or 'no serial'}")
    return " ".join(text.split())


def details(d):
    # Only query idle-safe health data. A missing SMART response is not a pass.
    info = []
    try:
        result = subprocess.run(["smartctl", "-n", "standby", "-H", "-j", d["path"]],
                                capture_output=True, timeout=3)
        passed = json.loads(result.stdout)["smart_status"]["passed"]
        info.append("SMART OK" if passed else "SMART FAILURE")
    except (OSError, KeyError, ValueError, subprocess.TimeoutExpired):
        info.append("SMART unknown")
    for p in d.get("children", []):
        if p.get("guid") != ESP or p["fstype"] != "vfat":
            continue
        try:
            files = subprocess.run(["mdir", "-b", "-i", p["path"], "::/EFI"],
                                   capture_output=True, timeout=3, text=True, errors="replace")
        except (OSError, subprocess.TimeoutExpired):
            continue
        for name in ("Microsoft", "ubuntu", "fedora", "debian", "systemd", "Fuji"):
            if f"/{name}".lower() in files.stdout.lower():
                info.append(("Windows" if name == "Microsoft" else name) + " EFI")
    return " · ".join(info)


def snapshot(d):
    d = dict(d)
    if d["pttype"] == "gpt":
        table = json.loads(output("sfdisk", "--json", d["path"]))["partitiontable"]
        check(table["label"] == "gpt" and table["sectorsize"] == d["log-sec"], "Unexpected GPT.")
        parts = {p["node"]: p for p in table.get("partitions", [])}
        check(set(parts) == {p["path"] for p in d.get("children", [])}, "Partition list changed.")
        for p in d.get("children", []):
            entry = parts[p["path"]]
            check(entry["size"] * d["log-sec"] == p["size"] and
                  p["partuuid"] and entry["uuid"].lower() == p["partuuid"].lower(), "Partition identity changed.")
            p.update(start=entry["start"], guid=entry["type"])
        d["table"] = table
    return d


def preview():
    return {"path": "/dev/nvme0n1", "size": 932*GIB, "model": "Preview SSD", "serial": "SAMPLE",
            "tran": "nvme", "pttype": "gpt", "log-sec": 512, "disk-seq": 1,
            "table": {"firstlba": 2048, "lastlba": 932*GIB//512-34},
            "children": [
                dict(partn=1, size=GIB, start=2048, guid=ESP, fstype="vfat"),
                dict(partn=2, size=610*GIB, start=2048+GIB//512,
                     guid="EBD0A0A2-B9E5-4433-87C0-68B6B72699C7", fstype="ntfs")]}


def lookup(token):
    if token == "preview":
        return preview()
    for d in inventory():
        if d["path"] == token.split(":")[0]:
            check(not reason(d), reason(d))
            d = snapshot(d)
            check(identity(d) == token, "Drive or partitions changed. Rescan.")
            return d
    raise ValueError("Drive disconnected. Rescan.")


def listing(d, sample=False):
    blocked = "" if sample else reason(d)
    if not blocked and not sample:
        try:
            d = snapshot(d)
        except (ValueError, KeyError, subprocess.CalledProcessError):
            blocked = "Unreadable partition table"
    if blocked:
        return f"-\t{describe(d)} — {blocked}"
    parts = [f"{p['partn']}:{p['size']}:{p['fstype'] or 'unknown'}:{p.get('start', -1)*d['log-sec']}"
             for p in d.get("children", [])]
    extra = "Windows EFI · simulated" if sample else details(d)
    gap = 0
    if "table" in d:
        gap = largest_gap(d, d["table"], set())[0]*d["log-sec"]
    return "\t".join(["preview" if sample else identity(d), describe(d) + " · " + extra,
                      str(d["size"]), str(gap), *parts])


def largest_gap(d, table, deleted):
    sector = d["log-sec"]
    alignment = MIB // sector
    first = table.get("firstlba", alignment)
    end = min(d["size"]//sector - 33, table.get("lastlba", d["size"]//sector - 34) + 1)
    gaps = []
    occupied = sorted((p["start"], p["size"]//sector) for p in d.get("children", [])
                      if p["partn"] not in deleted)
    for start, length in occupied + [(end, 0)]:
        check(first <= start, "Overlapping or invalid partition table.")
        aligned = (first + alignment - 1)//alignment * alignment
        gaps.append((max(0, start - aligned), aligned))
        first = start + length
    return max(gaps)


@dataclass
class Plan:
    roles: dict
    additions: list
    deleted: set
    summary: list
    erase: bool


def plan(d, spec):
    mode, fs, swap, encryption, amount, home, actions = spec.split(":")
    check(mode in ("whole", "alongside", "manual") and fs in ("ext4", "btrfs")
          and swap in ("none", "zram", "file", "partition") and encryption in ("plain", "luks"),
          "Invalid storage options.")
    check(amount.isdecimal() and home.isdecimal(), "Enter whole GiB sizes.")
    check(mode == "manual" or not actions, "Unexpected partition edits.")
    check(mode != "whole" or amount == "0", "Whole disk must use all space.")
    check(mode == "whole" or "table" in d or
          (mode == "manual" and not d["pttype"] and not d.get("children") and not d.get("fstype")),
          "Use an existing GPT or select Use entire disk to replace the partition table.")
    check(encryption == "plain" or (home == "0" and swap != "partition"),
          "For encryption, keep home and swap inside Linux or use zram.")
    sector = d["log-sec"]
    scale = GIB // sector
    alignment = MIB // sector
    parts = {p["partn"]: p for p in d.get("children", [])}
    roles, additions, deleted = {}, [], set()
    summary = []
    if mode == "whole":
        deleted.update(parts)
        summary.append("Erase all data and create a new GPT.")
    for item in actions.split(",") if actions else []:
        num, role = item.split("=")
        n = int(num)
        check(n in parts and n not in deleted and n not in roles.values(), "Unknown or repeated partition.")
        p = parts[n]
        if role == "delete":
            deleted.add(n)
            continue
        check(role in ("boot", "root", "home") and role not in roles, "Assign each mount point once.")
        if role == "boot":
            check(p["guid"] == ESP and p["fstype"] == "vfat" and p["size"] >= GIB,
                  "Reuse requires a FAT EFI system partition of at least 1 GiB.")
        if role == "root":
            check(p["guid"] == LINUX and p["size"] >= 15*GIB, "Format a Linux partition of at least 15 GiB.")
        if role == "home":
            check(p["fstype"] == "ext4" and p["guid"] == LINUX and home == "0" and encryption == "plain",
                  "Keep /home on existing ext4 only, without a new home or encrypted root.")
        roles[role] = n
    for n, p in parts.items():
        op = "Delete" if n in deleted else "Format /" if roles.get("root") == n else "Keep"
        if roles.get("home") == n:
            op = "Reuse /home"
        if roles.get("boot") == n:
            op = "Add boot files to"
        summary.append(f"{op} #{n} · {p['fstype'] or 'unknown'} · {p['size']/GIB:.2f} GiB")

    # All new partitions fit in one aligned gap. Retained sectors never move.
    table = {} if mode == "whole" else d.get("table", {})
    available, start = largest_gap(d, table, deleted)
    budget = int(amount)*scale if int(amount) else available
    check(budget <= available, f"Largest free extent: {available/scale:.2f} GiB.")
    sizes = {}
    if "boot" not in roles:
        sizes["boot"] = scale
    if int(home):
        sizes["home"] = int(home)*scale
    if swap == "partition":
        sizes["swap"] = 4*scale
    if "root" not in roles:
        sizes["root"] = budget - sum(sizes.values())
    else:
        check(not int(amount), "Set allocation to automatic when formatting an existing root.")
    check(sum(sizes.values()) <= budget, "Not enough contiguous space for this layout.")
    # A nominal 16 GiB disk also needs space for GPT and alignment.
    root_size = sizes["root"] if "root" in sizes else parts[roles["root"]]["size"]//sector
    check(root_size >= (15 + (4 if swap == "file" else 0))*scale - 2*alignment,
          "Leave at least 15 GiB for Linux plus 4 GiB if using a swap file.")
    used = set(parts) - deleted
    for role, size in sizes.items():
        n = next((i for i in range(1, 129) if i not in used), None)
        check(n, "No available GPT partition slot.")
        used.add(n)
        roles[role] = n
        guid = {"boot": ESP, "swap": SWAP}.get(role, LINUX)
        additions.append((n, start, size, guid))
        description = {"boot": "FAT32 /boot", "home": "ext4 /home", "root": f"{fs} /", "swap": "swap"}
        summary.append(f"Create #{n} · {description[role]} · {size/scale:.2f} GiB")
        start += size
    summary.append(f"Linux: {fs} · {'LUKS2' if encryption == 'luks' else 'unencrypted'} · swap: {swap}")
    if mode != "whole":
        summary.append("Add Fuji to the UEFI boot menu.")
    return Plan(roles, additions, deleted, summary, not table or bool(deleted) or "root" not in sizes)


def script(d, proposed, dump):
    if not dump:
        lines = ["label: gpt"]
    else:
        keep = {p["path"] for p in d.get("children", []) if p["partn"] not in proposed.deleted}
        lines = []
        for line in dump.splitlines():
            if line.startswith("/"):
                path = line.split()[0]
                if path not in keep:
                    continue
                keep.remove(path)
            lines.append(line)
        check(not keep, "Could not preserve the existing table.")
    for n, start, size, guid in proposed.additions:
        lines.append(f"{n}: start={start}, size={size}, type={guid}")
    return "\n".join(lines) + "\n"


def preflight(d, proposed, user):
    # Check reuse conflicts before deleting or formatting any other partition.
    for role in ("boot", "home"):
        n = proposed.roles.get(role)
        if not n or any(part[0] == n for part in proposed.additions):
            continue
        node = next(p for p in d["children"] if p["partn"] == n)
        with tempfile.TemporaryDirectory(dir="/run") as tmp:
            opts = "ro,nosuid,nodev,noexec" + (",noload" if role == "home" else "")
            subprocess.run(["mount", "-t", node["fstype"], "-o", opts, node["path"], tmp], check=True)
            try:
                if role == "boot":
                    conflicts = ("loader", "EFI/Fuji", "vmlinuz-linux", "initramfs-linux.img",
                                 "initramfs-linux-fallback.img")
                    stats = os.statvfs(tmp)
                    check(stats.f_bavail*stats.f_frsize >= 768*MIB, "EFI needs 768 MiB free.")
                else:
                    conflicts = (user,)
                check(not any(os.path.lexists(Path(tmp)/name) for name in conflicts),
                      f"Conflicting files in /{role}. Choose another partition or account.")
            finally:
                subprocess.run(["umount", tmp], check=True)


def apply(token, spec, answer, user):
    check(token != "preview" and os.geteuid() == 0 and Path("/run/archiso").is_dir(),
          "Requires the live installer.")
    d = lookup(token)
    proposed = plan(d, spec)
    check(answer == ("ERASE" if proposed.erase else "install"), "Unconfirmed storage plan.")
    preflight(d, proposed, user)
    path = d["path"]
    if proposed.additions or proposed.deleted:
        preserve = "table" in d and not spec.startswith("whole:")
        dump = output("sfdisk", "--dump", path) if preserve else ""
        data = script(d, proposed, dump)
        cmd = ["sfdisk", "--quiet", "--lock=yes", "--wipe", "never" if preserve else "always",
               "--wipe-partitions", "never", path]
        subprocess.run([*cmd, "--no-act"], input=data, text=True, check=True, stdout=sys.stderr)
        lookup(token)
        subprocess.run(cmd, input=data, text=True, check=True, stdout=sys.stderr)
        subprocess.run(["udevadm", "settle"], check=True)
    current = next(x for x in inventory() if x["path"] == path)
    check(not reason(current) and current["disk-seq"] == d["disk-seq"], "Drive changed.")
    after = snapshot(current)
    nodes = {p["partn"]: p for p in after.get("children", [])}
    for n, start, size, guid in proposed.additions:
        p = nodes[n]
        check((p["start"], p["size"], p["guid"]) == (start, size*d["log-sec"], guid),
              "New partition does not match the plan.")
    for p in d.get("children", []):
        if p["partn"] not in proposed.deleted:
            check(p == nodes[p["partn"]], "Retained partition changed.")
    for role in ("boot", "root", "home", "swap"):
        n = proposed.roles.get(role)
        print(nodes[n]["path"] if n else "-")
    print(proposed.roles["boot"])


def main(command, *args):
    if command == "--disks":
        for d in inventory():
            print(listing(d))
    elif command == "--sample":
        print(listing(preview(), True))
    elif command == "--plan":
        token, spec = args
        proposed = plan(lookup(token), spec)
        print("ERASE" if proposed.erase else "install")
        print(*proposed.summary, sep="\n")
    elif command == "--apply":
        apply(*args)
    else:
        raise ValueError("Unknown storage operation.")


if __name__ == "__main__":
    try:
        main(*sys.argv[1:])
    except (ValueError, OSError, KeyError, TypeError, StopIteration, subprocess.CalledProcessError) as exc:
        raise SystemExit(f"Storage: {exc}") from None
