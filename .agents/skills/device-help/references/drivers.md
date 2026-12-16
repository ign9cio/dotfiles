# Hardware detection and graphics

Check `uname -r`, `/usr/lib/modules/<running-kernel>`, `lspci -nnk` for
the relevant class and `lsusb` when available. Without USB utilities inspect
`idVendor`, `idProduct` and `product` under `/sys/bus/usb/devices/`.
Compare bound driver, expected module, device nodes and targeted messages
from `journalctl -k -b`. Identify a specific missing firmware file before
recommending a package. A recently upgraded kernel may require a planned
reboot before the installed modules match. Avoid swapping working drivers.

For graphics check `/sys/class/drm`, the compositor's selected outputs and
the relevant PCI devices. A missing GPU chart doesn't prove graphics failed:
Fuji uses `gpu_busy_percent` when exposed, otherwise the first NVIDIA GPU
through NVML from `nvidia-utils`. Compare `Super+P` with `nvidia-smi` if
applicable. Distinguish driver/library mismatch, unsupported telemetry and
a stale `fuji-panels` binary. For multi-GPU systems identify which GPU
drives the affected output. Arch owns driver selection; keep machine-specific
graphics packages out of shared installer defaults.
