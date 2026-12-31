# Development Collateral

This file contains some files useful for development.

- `clang-format.cfg` - Configuration settings for
  [`clang-format`](https://clang.llvm.org/docs/ClangFormat.html).
- `bump.py` - Update the version and CHANGELOG, then commit and tag the release.
  Run it through `tox run -e bump -- major`, replacing `major` with `minor` or
  `patch` when appropriate.
- `clean.py` - This file cleans most files that are created during development.
  Run it from the project root with any `python3` interpreter. It removes
  `.tox` as part of the cleanup, so run it only after finishing tox tasks.
- `patch_doctest.py` -
  The [doctest](https://docs.python.org/3/library/doctest.html) module
  from the Python standard library has an interesting limitation
  whereby it cannot run tests on extension modules. This file
  makes a local copy of `doctest.py` and patches it to be able to run
  on extension modules.
- `test-runner.py` - Used by `tox.ini` to run the tests, optionally under `gdb`.
  Developers should run tests through tox; there should be no need to run this
  script directly.
- `requirements.in` - Our direct requirements to run tests.
- `requirements.txt` - All pinned requirements to run tests.
- `run_coverage.sh` - A small shell one-liner placed into a file that
  will compile `fastnumbers`, run all tests, then run `lcov` and
  `genhtml` to create an HTML coverage report. Only tested on OSX.
