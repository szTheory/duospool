#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
"""Apply the pinned LibFuturo product checks to an unsigned local staging."""

import argparse
import plistlib
import runpy
import shutil
import subprocess
import tempfile
from pathlib import Path


DUOSPOOL_NOTICES = (
    "Resources/Notices/DuoSpool/LICENSE-MIT",
    "Resources/Notices/DuoSpool/LICENSE-APACHE",
)
NESTURBATOR_NOTICES = (
    "Resources/Notices/Nesturbator/LICENSE",
    "Resources/Notices/Nesturbator/THIRD-PARTY-NOTICES.md",
)
PROOF_ARGUMENTS = ("--verify-duospool-console", "--verify-duospool-acceptance")
PROOF_SELECTORS = (
    "driveDuoSpoolInstalledVerification",
    "finishDuoSpoolInstalledVerificationWithError:",
    "duoSpoolVerificationMode",
    "duoSpoolVerificationPath",
)
PROOF_MARKERS = (
    "duospool_player_probe:",
    "duospool_player_acceptance:",
    "duospool_audio_acceptance_v1",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checker", type=Path)
    parser.add_argument("bundle", type=Path)
    parser.add_argument("commands", type=Path)
    parser.add_argument("variant", choices=("production", "disabled"))
    args = parser.parse_args()
    policy = runpy.run_path(str(args.checker))
    inspect_bundle = policy["inspect_bundle"]
    boundary = inspect_bundle.__globals__
    require = policy["require"]
    failure = policy["BoundaryFailure"]
    expected = policy["PRODUCT_PROFILES"]["api7"]
    candidate = args.variant == "production"

    boundary["FORBIDDEN_ARGUMENTS"] += PROOF_ARGUMENTS
    boundary["FORBIDDEN_SELECTORS"] += PROOF_SELECTORS
    boundary["FORBIDDEN_WRITER_MARKERS"] += PROOF_MARKERS
    boundary["REQUIRED_NOTICES"] += NESTURBATOR_NOTICES
    if candidate:
        boundary["REQUIRED_NOTICES"] += DUOSPOOL_NOTICES

    try:
        require(args.bundle.is_dir() and not args.bundle.is_symlink(),
                "bundle-layout", "staged app is missing or is a symlink")
        require(args.bundle.name == expected["bundle_directory"],
                "bundle-identity", "unexpected staged app name")
        require(not any(path.is_symlink() for path in args.bundle.rglob("*")),
                "bundle-layout", "staged app contains a symlink")
        contents = args.bundle / "Contents"
        with (contents / "Info.plist").open("rb") as stream:
            info = plistlib.load(stream)
        require(info.get("CFBundleVersion") == info.get("CFBundleShortVersionString") == "0.2.0",
                "bundle-version", "unexpected pinned product version")
        require(all((contents / name).is_file()
                    for name in policy["DUAL_PROFILE_NOTICES"]),
                "bundle-notice", "dual-profile notices are incomplete")

        inspect_bundle(args.bundle, verify_signature=False)
        policy["inspect_compile_commands"](args.commands, "api7", True, True)

        executable = contents / "MacOS" / expected["executable"]
        strings = subprocess.check_output(["/usr/bin/strings", "-a", executable])
        require((b"selectDuoSpoolConsole:" in strings) == candidate,
                "bundle-route", "DuoSpool menu selector contradicts build variant")
        require((b"duospool-pce-hucard-2btn-v1" in strings) == candidate,
                "bundle-route", "DuoSpool profile contradicts build variant")

        with tempfile.TemporaryDirectory(dir=args.bundle.parent) as temp:
            contaminated = Path(temp) / args.bundle.name
            shutil.copytree(args.bundle, contaminated)
            (contaminated / "Contents/Resources/extra-fixture.pce").touch()
            policy["expect_mutation"](contaminated, "api7", "unexpected resource",
                                       "bundle-content")

        policy["expect_mutation"](
            args.bundle, "api7", "DuoSpool proof argument", "binary-argument-control",
            strings + b"\n--verify-duospool-console\n",
        )
    except (failure, OSError, plistlib.InvalidFileException, subprocess.CalledProcessError) as error:
        category = getattr(error, "category", "package-inspection")
        parser.exit(1, f"local_player_package: {category}: {error}\n")

    print(f"local_player_package: variant={args.variant} bundle=pass compile=pass "
          "controls=resource,proof-argument signature=not-checked result=pass")


if __name__ == "__main__":
    main()
