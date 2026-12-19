# Verification

Run checks from the repository root. Only the installer and Fuji have suites.

```sh
python3 -B -m unittest discover -s installer/tests
out=$(mktemp -d)
make -C fuji -j4 OUT="$out" check
# On a disposable graphical session with Python GObject and portal interfaces:
make -C fuji OUT="$out" check-panels check-portal
```

The installer tests use temporary homes and mock privileged commands.
Fuji builds native clients in the specified external directory and uses
isolated state and private session buses. Avoid the live `build` target for tests.
For end-to-end installation and login checks, [prepare the VM lab](../../installer/lab/README.md#create-the-base)
on a KVM host, then run `./installer/lab/run --all` to test both profiles.
The runner tests `HEAD` by default. To test a staged installer change, use
the lab's [`--checkout` workflow](../../installer/lab/README.md#test-the-installer).

## Debug a failed check

- **Unexpected recompilation:** run `make -n -C fuji OUT="$out" -W src/panels/settings/settings.h all`.
  This simulates a header change. Only translation units that include that
  header and their binary should rebuild. Inspect `obj/src/panels/settings/*.d`.
- **Works in the checkout only:** compare `readlink -f ~/.local/share/fuji` with
  the [path contract](architecture.md#path-contract).
- **Installed client shows old behavior:** check `fuji session status`,
  then `journalctl --user -b -u fuji-panels.service` with the relevant
  [unit name](../../fuji/README.md#client-index). A verification build is
  separate from `fuji build`. See [reload rules](fuji.md#which-changes-go-live).
