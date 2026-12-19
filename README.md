# ReactOS SetupAPI `AddService=,2` stale error reproduction

This repository reproduces a ReactOS SetupAPI defect on the x64 MSVC debug
nightly build `0.4.17-dev-1443-ga9f9b6b`
(commit `a9f9b6b3564265852255ed984eca1db303a785bb`).

The GitHub Actions workflow downloads the pinned boot CD archive and verifies
its SHA-256, patches the boot menu and unattended answer file, installs
ReactOS into a QEMU disk with TCG, runs a small PE probe in the installed
guest, and asserts that `SetupInstallServicesFromInfSectionExW` returns
success with `GetLastError() == ERROR_SUCCESS` for an INF `.Services` section
containing the Windows NULL-driver line `AddService=,2`.

The x64 nightly workflow uses QEMU TCG to avoid an unrelated `ntoskrnl.exe`
assertion seen on nested AMD KVM GitHub runners; the 0.4.16 i386 release
workflow stays on KVM because that stop is a debug build's assertion and no
release run has hit it.

On the pinned build the assertion fails: the call returns `1` while
`GetLastError()` is `87` (`ERROR_INVALID_PARAMETER`).

It supports the report
"ReactOS 0.4.17-dev-1443-ga9f9b6b SetupAPI returns success but leaves ERROR_INVALID_PARAMETER for AddService=,2"
in `doc/troubleshooting/reactos-setupapi-fails-an-inf-whose-addservice-names-no-service.md`
of the accompanying troubleshooting repository.

## Files

- `probe/probe.c`, `probe/setupapi.def`, `probe/kernel32.def`: a freestanding
  Windows PE probe that opens `C:\mvm\t.inf` and calls
  `SetupInstallServicesFromInfSectionExW` on its sections.
- `probe/t.inf`: the INF fixture.
- `first-logon/MVMSETUP.CMD`: runs at first logon, copies the probe and INF
  into `C:\mvm`, runs the probe, and copies its output to the result disk.
- `scripts/prepare_iso.py`: patches the downloaded boot CD in place so setup
  runs unattended and the first logon starts `MVMSETUP.CMD`.
- `.github/workflows/reproduce.yml`: the clean-runner reproduction of nightly build 0.4.17-dev-1443-ga9f9b6b.
- `.github/workflows/release-0.4.16.yml`: the clean-runner reproduction of release 0.4.16 (i386).
- `probe/setupapi-32.def`, `probe/kernel32-32.def`: import definitions for the i386 probe build.

## Running

Push to the repository or run the workflow manually. The run ends red on the
step named `Assert SetupInstallServicesFromInfSectionExW leaves ERROR_SUCCESS for AddService=,2`
when the defect is present.
