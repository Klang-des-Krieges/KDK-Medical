
#!/usr/bin/env python3

import re
import subprocess
import sys
from pathlib import Path

# Configuration
REMOTE = "origin"
LICENSE_FILE = Path("license.txt")
VERSION_LINE = re.compile(r"Complete source code of version (\d+\.\d+\.\d+)")


def git(*args):
    """Run a git command and return its output."""
    result = subprocess.run(
        ["git", *args],
        capture_output=True,
        text=True
    )

    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "Git command failed")

    return result.stdout.strip()


def confirm(message):
    answer = input(f"\n{message} [y/N]: ").strip().lower()
    return answer in ("y", "yes")


def version_tuple(version):
    return tuple(int(part) for part in version.split("."))


def read_current_version(content):
    """Read the last released version from license.txt."""
    match = VERSION_LINE.search(content)
    if not match:
        sys.exit(
            f"Error: No line 'Complete source code of version X.Y.Z' "
            f"found in {LICENSE_FILE}."
        )
    return match.group(1)


def version_regex(version):
    """Match the version exactly, not as part of a longer number."""
    return re.compile(rf"(?<![\d.]){re.escape(version)}(?![\d.])")


def main():
    print("=== KDK Medical Release Script ===\n")

    # Check repository
    try:
        git("rev-parse", "--is-inside-work-tree")
    except RuntimeError:
        sys.exit("Error: Not inside a Git repository.")

    # Check working tree
    if git("status", "--porcelain"):
        sys.exit(
            "Error: Working tree is not clean.\n"
            "Please commit or stash your changes first."
        )

    # Check branch
    branch = git("branch", "--show-current")
    if not branch:
        sys.exit("Error: You are in detached HEAD state.")

    # Read current version from license.txt
    if not LICENSE_FILE.is_file():
        sys.exit(f"Error: {LICENSE_FILE} not found.")

    content = LICENSE_FILE.read_text(encoding="utf-8")
    current_version = read_current_version(content)

    major, minor, patch = version_tuple(current_version)
    suggested_version = f"{major}.{minor}.{patch + 1}"

    print(f"Current version in {LICENSE_FILE}: {current_version}")

    # Ask for version
    version = input(
        f"Enter the new version [{suggested_version}]: "
    ).strip() or suggested_version

    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        sys.exit("Error: Invalid version format.")

    if version_tuple(version) <= version_tuple(current_version):
        sys.exit(
            f"Error: New version {version} must be greater than "
            f"{current_version}."
        )

    tag = f"v{version}"

    # Check existing tag
    existing_tags = git("tag", "--list", tag)
    if existing_tags:
        sys.exit(f"Error: Tag {tag} already exists.")

    # Check remote
    remotes = git("remote")
    if REMOTE not in remotes.splitlines():
        sys.exit(f"Error: Remote '{REMOTE}' does not exist.")

    # Create tag on current HEAD
    print(f"\nCreating tag {tag} on current HEAD...")
    git("tag", "-a", tag, "-m", f"Release {tag}")
    print(f"Tag {tag} created.")

    # Update license.txt
    updated, occurrences = version_regex(current_version).subn(
        version, content
    )

    LICENSE_FILE.write_text(updated, encoding="utf-8")

    print(f"\nUpdated {LICENSE_FILE}")
    print(f"Replaced {current_version} with {version}")
    print(f"Occurrences changed: {occurrences}")

    # Show changes
    print("\n=== Changes in license.txt ===\n")
    print(git("diff", "--", str(LICENSE_FILE)))

    if not confirm("Do you want to commit these changes?"):
        LICENSE_FILE.write_text(content, encoding="utf-8")
        git("tag", "-d", tag)
        print("Release cancelled. Changes and local tag reverted.")
        return

    # Commit
    git("add", str(LICENSE_FILE))
    git("commit", "-m", f"Update license version to {version}")

    commit_hash = git("rev-parse", "--short", "HEAD")

    print("\n=== Commit created ===")
    print(f"Commit: {commit_hash}")
    print(f"Branch: {branch}")
    print(f"Tag:    {tag}")

    # Show pending push information
    print("\n=== Changes to be pushed ===\n")
    print("Commit:")
    print(git("log", "-1", "--oneline"))

    print("\nFiles changed:")
    print(git("show", "--stat", "--oneline", "HEAD"))

    print("\nTags to push:")
    print(tag)

    # Final confirmation
    if not confirm(f"Push commit and tag to {REMOTE}?"):
        print("\nPush cancelled.")
        print("Your commit and tag remain locally.")
        return

    # Push commit and tag
    print("\nPushing commit...")
    git("push", REMOTE, branch)

    print("Pushing tag...")
    git("push", REMOTE, tag)

    print(f"\nRelease {tag} successfully pushed!")


if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, OSError) as error:
        sys.exit(f"\nError: {error}")
