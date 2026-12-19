#!/usr/bin/env python3
"""Patch a ReactOS boot CD in place for unattended install and first logon."""

import pathlib
import subprocess
import sys

CRLF = b"\r\n"

LOADER_MENU = """[FREELOADER]
DefaultOS=Setup
TimeOut=0

[Display]
TitleText=ReactOS
MinimalUI=Yes

[Operating Systems]
Setup="Setup"

[Setup]
BootType=ReactOSSetup
Options=/SIFOPTIONSOVERRIDE /NODEBUG /FASTDETECT /NOGUIBOOT
"""

UNATTEND = """[Unattend]
Signature = "$ReactOS$"
UnattendSetupEnabled = yes
DestinationDiskNumber = 0
DestinationPartitionNumber = 1
InstallationDirectory=ReactOS
BootLoaderLocation=2
FullName="repro"
ComputerName="SETUPAPIREPRO"
AdminPassword="repro"
TimeZoneIndex=85
DisableAutoDaylightTimeSet = 1
FormatPartition=1
AutoPartition = 1
FsType = 0
RappsDownload = no
LocaleID = 409
InstallationType = 0

[GuiRunOnce]
%SystemRoot%\\system32\\cmd.exe /c for %d in (D E F G H) do if exist %d:\\MVMSETUP.CMD %d:\\MVMSETUP.CMD

[Shell]
DefaultThemesOff = yes
"""


def read_member(iso_path: pathlib.Path, member: str) -> bytes:
    result = subprocess.run(
        ["bsdtar", "-xOf", str(iso_path), member],
        capture_output=True,
        check=False,
    )
    if result.returncode != 0:
        raise FileNotFoundError(member)
    return result.stdout


def padded(length: int, text: str, what: str) -> bytes:
    body = text.replace("\n", "\r\n").encode("latin1")
    if len(body) > length:
        raise SystemExit(f"{what} replacement is {len(body)} bytes, longer than {length}")
    fill = (CRLF * ((length + 1) // 2))[:length]
    return body + fill[len(body):]


def only_offset(iso: bytes, original: bytes, what: str) -> int:
    first = iso.find(original)
    if first < 0:
        raise SystemExit(f"{what} was not found in the ISO")
    if iso.find(original, first + 1) >= 0:
        raise SystemExit(f"{what} occurs more than once in the ISO")
    return first


def main() -> None:
    iso_path = pathlib.Path(sys.argv[1])
    iso = iso_path.read_bytes()
    unattend_member = None
    for candidate in ("amd64/unattend.inf", "i386/unattend.inf"):
        try:
            read_member(iso_path, candidate)
        except FileNotFoundError:
            continue
        unattend_member = candidate
        break
    if unattend_member is None:
        raise SystemExit("neither amd64/unattend.inf nor i386/unattend.inf was found in the ISO")
    replacements = [
        ("freeldr.ini", LOADER_MENU),
        (unattend_member, UNATTEND),
    ]
    with iso_path.open("r+b") as handle:
        for member, text in replacements:
            original = read_member(iso_path, member)
            offset = only_offset(iso, original, member)
            handle.seek(offset)
            handle.write(padded(len(original), text, member))


if __name__ == "__main__":
    main()
