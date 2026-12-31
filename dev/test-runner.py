#! /usr/bin/env python3
"""
Run tests using gdb as a means to catch segfaults.

If gdb is not installed, it just runs the tests.
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path


def _run_pytest(my_python: str, args: list[str]) -> int:
    command = [my_python, "-m", "pytest", *args]
    if "FN_DEBUG" in os.environ:
        try:
            return subprocess.call(
                ["gdb", "-ex", "run", "-ex", "bt", "-ex", "quit", "--args", *command]
            )
        except OSError:
            pass
    return subprocess.call(command)


my_python = sys.argv[1]
other_args = sys.argv[2:]
test_result = _run_pytest(my_python, other_args)
if test_result:
    sys.exit(test_result)

# Markdown code-block plugins execute snippets as Python; these pycon blocks
# need doctest's prompt/output matching. Strip fences so pytest doesn't treat
# the closing fence as expected output.
markdown = Path("README.md").read_text(encoding="utf-8")
doctests = re.findall(
    r"^```[ \t]*pycon[ \t]*\n(.*?)^```[ \t]*$",
    markdown,
    flags=re.MULTILINE | re.DOTALL,
)
if not doctests:
    sys.exit("No README doctest blocks found.")

with tempfile.TemporaryDirectory(dir=".") as temp_dir:
    doctest_file = Path(temp_dir, "README.txt")
    doctest_file.write_text("\n\n".join(doctests), encoding="utf-8")
    sys.exit(_run_pytest(my_python, ["--doctest-glob=README.txt", str(doctest_file)]))
