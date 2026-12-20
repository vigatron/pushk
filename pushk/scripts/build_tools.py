#!/usr/bin/env python3
"""
build_tools.py — builds all external utility projects from the extapps folder.

Before building, it runs update_external_tools.py to update the sources
(submodules are brought to the main branch). Skip update with --skip-update.

For each project:
  1. checks that it is on branch "main"
  2. cmake configure + build (out-of-source, in extapps/_build/<name>)
  3. copies the binary to ~/bin/pushk2/

Parameters:
  --only NAME     build only the specified utility (flag can be repeated)
  --jobs N        parallel build of N projects (default 1)
  --skip-update   do not run update_external_tools.py before building

On any error — prints it and exits with code 1.
"""

import argparse
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROJECTS = [
    "pushk2pre1move",
    "pushk2pre2spc",
    "pushk2pre3rdrop",
    "pushk2pre4bf16",
    "pushk2pre5xsvf",
    "pushk2pre6splmr",
    "pushk2pre7rle",
    "pushk2scn1svg",
    "vhpack81treesvg",
]

SCRIPTS_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPTS_DIR.parent
EXAPPS_DIR = REPO_ROOT / "extapps"
BUILD_DIR = EXAPPS_DIR / "_build"
DEST_DIR = Path.home() / "bin" / "pushk2"


class BuildError(Exception):
    """Build error for a single project."""


def run(cmd: list[str], cwd: Path) -> str:
    print(f"  $ {' '.join(cmd)}")
    try:
        result = subprocess.run(
            cmd, cwd=str(cwd), capture_output=True, text=True, check=False
        )
    except FileNotFoundError as e:
        raise BuildError(f"command not found: {e}") from e
    if result.returncode != 0:
        message = [f"command exited with code {result.returncode}"]
        if result.stdout:
            message.append("STDOUT:\n" + result.stdout)
        if result.stderr:
            message.append("STDERR:\n" + result.stderr)
        raise BuildError("\n".join(message))
    return result.stdout


def check_branch(project_dir: Path) -> None:
    branch = run(["git", "rev-parse", "--abbrev-ref", "HEAD"], project_dir).strip()
    if branch != "main":
        raise BuildError(f"{project_dir.name}: on branch '{branch}', expected 'main'")


def find_binary(build_dir: Path, name: str) -> Path | None:
    candidates = [
        build_dir / name,
        build_dir / "bin" / name,
        build_dir / "Release" / name,
        build_dir / "bin" / "Release" / name,
        build_dir / f"{name}.exe",
    ]
    for c in candidates:
        if c.is_file():
            return c
    # recursive search as fallback
    for p in build_dir.rglob(name):
        if p.is_file():
            return p
    for p in build_dir.rglob(f"{name}.exe"):
        if p.is_file():
            return p
    return None


def update_sources(names: list[str], jobs: int, skip_update: bool) -> None:
    """Runs update_external_tools.py to update sources before building."""
    if skip_update:
        print("\n--- Skipping source update (--skip-update) ---")
        return

    print("\n=== Updating utility sources ===")
    update_script = SCRIPTS_DIR / "update_external_tools.py"
    cmd = [sys.executable, str(update_script)]
    for name in names:
        cmd += ["--only", name]
    cmd += ["--jobs", str(max(1, jobs))]
    print(f"  $ {' '.join(cmd)}")
    result = subprocess.run(cmd, cwd=str(REPO_ROOT), check=False)
    if result.returncode != 0:
        raise BuildError(
            f"update_external_tools.py exited with code {result.returncode}"
        )


def build_project(project_dir: Path) -> None:
    print(f"\n=== {project_dir.name} ===")

    # 1. Check branch
    check_branch(project_dir)

    # 2. CMake build (out-of-source, outside project sources)
    build_dir = BUILD_DIR / project_dir.name
    build_dir.mkdir(parents=True, exist_ok=True)
    run(
        [
            "cmake",
            "-S",
            str(project_dir),
            "-B",
            str(build_dir),
            "-DCMAKE_BUILD_TYPE=Release",
        ],
        EXAPPS_DIR,
    )
    run(["cmake", "--build", str(build_dir), "--parallel"], EXAPPS_DIR)

    # 3. Copy binary
    binary = find_binary(build_dir, project_dir.name)
    if binary is None:
        raise BuildError(
            f"{project_dir.name}: binary '{project_dir.name}' not found in {build_dir}"
        )

    DEST_DIR.mkdir(parents=True, exist_ok=True)
    dest = DEST_DIR / project_dir.name
    shutil.copy2(binary, dest)
    dest.chmod(0o755)
    print(f"  -> {binary}  =>  {dest}")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Build external utilities from extapps and install to ~/bin/pushk2/",
    )
    parser.add_argument(
        "--only",
        action="append",
        metavar="NAME",
        default=None,
        help="build only the specified utility (flag can be repeated)",
    )
    parser.add_argument(
        "--jobs",
        type=int,
        default=1,
        metavar="N",
        help="number of parallel builds (default 1)",
    )
    parser.add_argument(
        "--skip-update",
        action="store_true",
        help="do not run update_external_tools.py before building",
    )
    return parser.parse_args()


def main() -> None:
    args = parse_args()

    names = args.only if args.only else PROJECTS
    unknown = [n for n in names if n not in PROJECTS]
    if unknown:
        print(f"ERROR: unknown utilities: {', '.join(unknown)}", file=sys.stderr)
        sys.exit(1)

    # Update sources before building (unless disabled)
    update_sources(names, args.jobs, args.skip_update)

    print(f"Extapps  : {EXAPPS_DIR}")
    print(f"Build dir: {BUILD_DIR}")
    print(f"Dest dir : {DEST_DIR}")

    for name in names:
        project_dir = EXAPPS_DIR / name
        if not project_dir.is_dir():
            print(
                f"ERROR: project folder not found: {project_dir}\n"
                f"       run: python3 {SCRIPTS_DIR / 'update_external_tools.py'} --init",
                file=sys.stderr,
            )
            sys.exit(1)

    errors: list[str] = []

    def worker(name: str) -> None:
        try:
            build_project(EXAPPS_DIR / name)
        except BuildError as e:
            errors.append(f"{name}: {e}")

    jobs = max(1, args.jobs)
    if jobs == 1:
        for name in names:
            worker(name)
    else:
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            list(pool.map(worker, names))

    if errors:
        print("\nERROR: build completed with errors:", file=sys.stderr)
        for e in errors:
            print(f"  - {e}", file=sys.stderr)
        sys.exit(1)

    print(f"\nBuilt and installed: {len(names)}.")


if __name__ == "__main__":
    main()
