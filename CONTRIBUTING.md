# Contributing

Contributions to `fastnumbers` are welcome, from bug fixes and documentation
updates to improvements to its parsing algorithms.

## Issues and pull requests

File an issue before creating a pull request. This applies to every pull
request: the issue should exist first, and the pull request must link to it.
Use the issue to discuss the problem or proposed change.

A pull request should describe the solution and explain why that approach was
chosen. Do not simply restate the issue. Do not include test counts or claims
that checks passed in the pull request description; CI reports check results.

Disclose agent assistance in every pull request by selecting one label from the
five-point scale below. Select the label that honestly reflects the work:

1. **Minimal-to-no AI use**
2. **Human/Agent partner**
3. **Human-prompted, agent-written; human fully reviewed and understands all code**
4. **Human-prompted, agent-written; human partially understands code**
5. **Human has not reviewed code**

## Code contributions

Contributions that change the public API should preserve backwards
compatibility unless there is a good reason not to. Include focused tests for
behavior changes.

## Codebase structure

For a high-level map of the C++ architecture and conversion data flow, see the
[developer architecture overview](docs/source/development.rst).

## Changelog entries

Pull requests should add an entry under `Unreleased` in `CHANGELOG.md`, following
the [Keep a Changelog 1.0.0 guidelines](https://keepachangelog.com/en/1.0.0/).
Describe the user-facing change, rather than listing implementation details.
Include contributor attribution in the parenthetical GitHub-linked format used
by nearby entries. Purely internal changes, such as comment-only updates, may
not need a changelog entry; note that in the pull request.

## Development checks

Use `tox` for formatting, linting, type checking, tests, documentation builds,
and other actions defined in [tox.ini](tox.ini). For example:

```sh
tox run -e format
tox run -f lint
tox run -f types
tox run -e py313
tox run -e py313t
tox run -e py313-nonumpy
tox run -e docs
```

The `format` environment applies formatting changes; `lint-format` checks
formatting without changing files. The `lint` factor runs all four lint
environments, and the `types` factor runs both type checkers. To run one check
at a time, use its environment directly:

```sh
tox run -e lint-format
tox run -e lint-compile
tox run -e lint-static
tox run -e lint-package
tox run -e types-mypy
tox run -e types-pyright
```

Test environments are named for the Python version, such as `py313`; the
corresponding `py313-nonumpy` environment checks importing without NumPy.
Change the version suffix to select another configured Python version.
`tox run` runs the default set of lint, type-checking, and test environments.
Free-threaded environments append `t` to the version, such as `py315t`; they
require the corresponding free-threaded interpreter and set `PYTHON_GIL=0`.
Their tests additionally check that importing `fastnumbers` leaves the GIL
disabled.

For an action not exposed as a tox environment, use an appropriate
tox-managed environment under `.tox` rather than a global tool or Python
environment. For example:

```sh
tox run -e py313 --notest
tox exec -e py313 -- python path/to/script.py
```

The Hypothesis profile controls how many randomized test examples are tried.
The `fast` profile runs fewer examples, while `thorough` runs more:

```sh
tox run -- --hypothesis-profile fast
tox run -- --hypothesis-profile thorough
```

To run the performance analysis for a Python version, use its profiling
environment. For example, this runs it with Python 3.13:

```sh
tox run -e py313-prof
```

Run `python3 dev/clean.py` to remove all development artifacts.

## Documentation contributions

Documentation lives in `docs/` and is written in reStructuredText, using
Sphinx. Follow the existing documentation style: a soft limit of 79 characters
per line and a semi-formal, friendly, approachable tone.
