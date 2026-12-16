# Graphics are configured in Arch

For the standard `linux` kernel, add the matching packages in archinstall or
run **one appropriate command** on the installed Arch system. If the driver
already works, keep it. The desktop installer does not select, replace or
blacklist drivers. Headless machines can skip this step.

| Hardware | Example on installed Arch |
| --- | --- |
| Supported modern NVIDIA, including RTX 4060 | `sudo pacman -Syu nvidia-open nvidia-utils` |
| Recent AMD Radeon | `sudo pacman -Syu mesa vulkan-radeon` |
| Recent Intel graphics | `sudo pacman -Syu mesa vulkan-intel` |

`nvidia-open` is NVIDIA's official open kernel module, paired with proprietary
userspace in `nvidia-utils`. Check [NVIDIA compatibility](https://wiki.archlinux.org/title/NVIDIA)
for older cards or other kernels. DKMS needs headers for each installed kernel.
On [hybrid machines](https://wiki.archlinux.org/title/PRIME) configure both GPUs.

Reboot after driver changes. Use `lspci -nnk` (`pciutils`) to check **Kernel
driver in use** for each display controller. For NVIDIA, check `nvidia-smi`
and `cat /sys/module/nvidia_drm/parameters/modeset` (expect `Y`). If login
returns to Ly, switch to Ctrl+Alt+F3 and inspect `journalctl -b -k` and the
Hyprland log. A successful package transaction alone does not verify EGL.
