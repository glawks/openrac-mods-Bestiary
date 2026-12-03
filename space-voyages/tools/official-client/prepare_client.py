#!/usr/bin/env python3
"""Check, apply or reverse the private transport on one pinned OpenRAC checkout."""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path)
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--apply", action="store_true")
    action.add_argument("--revert", action="store_true")
    action.add_argument("--check", action="store_true")
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    metadata = json.loads((here / "source.json").read_text(encoding="utf-8"))
    patch = here / metadata["patch"]
    if hashlib.sha256(patch.read_bytes()).hexdigest() != metadata["patch_sha256"]:
        parser.error("The scene transport patch does not match source.json")
    checkout = args.checkout.resolve(strict=True)

    def git(*arguments):
        return subprocess.run(["git", "-C", str(checkout), *arguments],
                              capture_output=True, text=True, encoding="utf-8", errors="replace")

    head = git("rev-parse", "HEAD")
    if head.returncode or head.stdout.strip() != metadata["upstream_commit"]:
        parser.error("Use the exact upstream commit recorded in source.json; no checkout is changed")
    forward = git("apply", "--check", str(patch))
    reverse = git("apply", "--reverse", "--check", str(patch))
    if args.revert:
        if reverse.returncode:
            parser.error("Cannot reverse cleanly; local changes are left untouched")
        result = git("apply", "--reverse", str(patch))
        if result.returncode:
            parser.error(result.stderr.strip())
        print("Reversed the private scene transport; public SDK and checkout commit are unchanged")
    elif reverse.returncode == 0:
        print("The pinned client already has the private scene transport")
    elif forward.returncode:
        parser.error("Patch does not apply cleanly; local changes are left untouched:\n" + forward.stderr.strip())
    elif args.apply:
        result = git("apply", str(patch))
        if result.returncode:
            parser.error(result.stderr.strip())
        print("Applied the private scene transport without changing the public SDK table")
    else:
        print("The patch applies cleanly to the pinned client; use --apply to prepare it")


if __name__ == "__main__":
    main()
