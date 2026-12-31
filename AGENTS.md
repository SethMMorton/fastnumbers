# Agent instructions

Before making changes, read [CONTRIBUTING.md](CONTRIBUTING.md) and follow it
as the source of truth for contribution policies, changelog entries, pull
requests, and development checks.

For a high-level map of the C++ architecture and conversion data flow, see the
[developer architecture overview](docs/source/development.rst).

Avoid editing generated build artifacts. Run `python3 dev/clean.py` only when
cleanup is needed: it removes generated files and directories, including
`.tox`, so tox environments must be recreated afterward.
