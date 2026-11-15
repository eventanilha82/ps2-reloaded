"""Validate owned output namespaces before creating files or directories."""
from pathlib import Path


def private_path(root, relative, *, directory=True):
    path = Path(relative)
    if path.is_absolute() or not path.parts or '..' in path.parts:
        raise ValueError('Output must be relative to the workspace')
    current = root.resolve(strict=True)
    for index, component in enumerate(path.parts):
        current = current / component
        if current.is_symlink():
            raise ValueError('Output namespace must not contain symlinks')
        want_directory = directory or index + 1 < len(path.parts)
        if current.exists() and ((want_directory and not current.is_dir()) or
                                 (not want_directory and not current.is_file())):
            raise ValueError('Output namespace has an unexpected file type')
    return current
