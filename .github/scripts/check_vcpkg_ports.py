#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Report vcpkg ports that are newer upstream than in our pinned baseline.

TermX pins vcpkg (vcpkg.json "builtin-baseline"), so security fixes in libssh2,
OpenSSL, SQLite or zlib reach TermX only when the baseline moves. This compares
each port's version at the baseline with vcpkg's master branch and exits with
status 1 when any of them changed, so a scheduled CI run turns red.

Usage: check_vcpkg_ports.py [path/to/vcpkg.json]
"""
import json
import subprocess
import sys
import tempfile

PORTS_ALWAYS = ["openssl", "zlib"]   # pulled in by libssh2's features


def git(repo, *args):
    return subprocess.run(["git", "-C", repo, *args], check=True, capture_output=True, text=True).stdout


def port_version(repo, rev, port):
    try:
        data = json.loads(git(repo, "show", f"{rev}:ports/{port}/vcpkg.json"))
    except subprocess.CalledProcessError:
        return None
    for key in ("version", "version-semver", "version-date", "version-string"):
        if key in data:
            return f"{data[key]}#{data.get('port-version', 0)}"
    return "?"


def main():
    manifest = sys.argv[1] if len(sys.argv) > 1 else "vcpkg.json"
    with open(manifest, encoding="utf-8") as f:
        m = json.load(f)
    baseline = m["builtin-baseline"]
    ports = [d if isinstance(d, str) else d["name"] for d in m.get("dependencies", [])]
    ports += [p for p in PORTS_ALWAYS if p not in ports]

    with tempfile.TemporaryDirectory() as repo:
        git(repo, "init", "-q")
        git(repo, "remote", "add", "origin", "https://github.com/microsoft/vcpkg")
        git(repo, "fetch", "-q", "--depth=1", "--filter=blob:none", "origin", baseline)
        git(repo, "fetch", "-q", "--depth=1", "--filter=blob:none", "origin", "master")
        master = git(repo, "rev-parse", "FETCH_HEAD").strip()
        print(f"baseline {baseline}\nmaster   {master}\n")
        changed = []
        for port in ports:
            old = port_version(repo, baseline, port)
            new = port_version(repo, master, port)
            mark = "" if old == new else "  <-- changed"
            print(f"{port:10} {old or '-':>20} {new or '-':>20}{mark}")
            if old != new:
                changed.append(port)
    if changed:
        print(f"\nUpdate builtin-baseline in vcpkg.json and VCPKG_COMMIT in ci.yml to {master} "
              f"and check the release notes of: {', '.join(changed)}")
        return 1
    print("\nAll ports are current.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
