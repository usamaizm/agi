"""Shared validation and discovery for the canonical application source manifest."""
from pathlib import Path, PurePosixPath, PureWindowsPath
import re

APPLICATION_SOURCE_DIRS = ("", "src")
WINDOWS_RESERVED_NAMES = {"CON", "PRN", "AUX", "NUL"} | {
    f"{prefix}{number}" for prefix in ("COM", "LPT") for number in range(1, 10)
}


def normalize_source_name(name):
    """Validate a portable, repository-relative C source path."""
    if not isinstance(name, str) or not name or "\\" in name:
        raise ValueError(f"invalid source path: {name!r}")
    path = PurePosixPath(name)
    windows_path = PureWindowsPath(name)
    if (path.is_absolute() or windows_path.is_absolute() or windows_path.drive
            or path.as_posix() != name
            or any(part in ("", ".", "..") for part in path.parts)
            or any(not re.fullmatch(r"[A-Za-z0-9_.-]+", part) or part.endswith(".")
                   or part.split(".", 1)[0].upper() in WINDOWS_RESERVED_NAMES
                   for part in path.parts)):
        raise ValueError(f"source paths must be normalized, portable, and repository-relative: {name!r}")
    if path.suffix != ".c":
        raise ValueError(f"source path must end in .c: {name!r}")
    return path.as_posix()


def source_names(root, names):
    """Validate manifest entries, containment, existence, and Windows collisions."""
    normalized = [normalize_source_name(name) for name in names]
    if len(normalized) != len(set(normalized)):
        raise ValueError("sources.txt contains duplicate source entries")
    folded = [name.casefold() for name in normalized]
    if len(folded) != len(set(folded)):
        raise ValueError("sources.txt contains paths that collide on case-insensitive filesystems")
    for name in normalized:
        path = root.joinpath(*PurePosixPath(name).parts)
        if not path.is_file():
            raise ValueError(f"manifest source does not exist: {name}")
        if not path.resolve().is_relative_to(root.resolve()):
            raise ValueError(f"manifest source escapes repository root: {name}")
    return normalized


def discover_application_sources(root):
    """Discover C files only in declared application roots, excluding research and tests."""
    found = set()
    for relative_root in APPLICATION_SOURCE_DIRS:
        directory = root / relative_root if relative_root else root
        if directory.is_dir():
            found.update(path.relative_to(root).as_posix()
                         for path in directory.glob("*.c") if path.is_file())
            if relative_root:
                found.update(path.relative_to(root).as_posix()
                             for path in directory.rglob("*.c") if path.is_file())
    return sorted(found)


def application_headers(root):
    """Return root and src headers/includes, keyed by stable relative path."""
    found = []
    for relative_root in APPLICATION_SOURCE_DIRS:
        directory = root / relative_root if relative_root else root
        if directory.is_dir():
            patterns = ("*.h", "*.inc") if not relative_root else ("**/*.h", "**/*.inc")
            for pattern in patterns:
                found.extend(path for path in directory.glob(pattern) if path.is_file())
    return sorted(set(found), key=lambda path: path.relative_to(root).as_posix())


def application_source_path(root, filename):
    """Resolve an application source by path or unique basename for policy tables."""
    if "/" in filename:
        normalized = normalize_source_name(filename)
        if normalized not in discover_application_sources(root):
            raise FileNotFoundError(f"application source not found: {normalized}")
        return root.joinpath(*PurePosixPath(normalized).parts)
    matches = [
        root / name for name in discover_application_sources(root)
        if PurePosixPath(name).name == filename
    ]
    if not matches:
        raise FileNotFoundError(f"application source not found: {filename}")
    if len(matches) != 1:
        relative = [path.relative_to(root).as_posix() for path in matches]
        raise ValueError(f"ambiguous application source {filename}: {relative}")
    return matches[0]
