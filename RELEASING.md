# Release checklist

## Prepare the release

- [ ] Confirm the release changes are on the intended branch and CI is passing.
- [ ] Update the `Unreleased` section in `CHANGELOG.md` for all changes since
      the previous release. Follow the style at
      [Keep a Changelog](https://keepachangelog.com/).
- [ ] Review the changelog and ensure the tracked worktree is clean. The bump
      command refuses to run when tracked files have uncommitted changes.

## Bump the version

- [ ] Choose `major`, `minor`, or `patch`, then run the matching command:

  ```sh
  tox run -e bump -- patch
  ```

  Replace `patch` with `minor` or `major` when appropriate. This command
  updates `CHANGELOG.md`, creates the version-bump commit, and creates a tag
  named for the new version. Review the changelog, commit, and tag before
  pushing.

## Publish

- [ ] Push the release commit on the intended branch:

  ```sh
  git push
  ```

- [ ] Push only the new version tag:

  ```sh
  git push origin VERSION
  ```

  Replace `VERSION` with the version created by the bump command. Pushing a
  tag triggers the deploy workflow, so only push the intended release tag.
- [ ] Follow the tagged
      [GitHub Actions run](https://github.com/SethMMorton/fastnumbers/actions)
      until all builds finish and the release is published to
      [PyPI](https://pypi.org/project/fastnumbers/#history).
- [ ] Confirm that the new version appears on PyPI.

## Verify the published package

- [ ] Create the tox environment if it does not exist:

  ```sh
  tox run -e py315 --notest
  ```

- [ ] Use that isolated environment to install and import the published version:

  ```sh
  tox exec -e py315 -- python -m pip install --upgrade --force-reinstall fastnumbers==VERSION
  tox exec -e py315 -- python -c "import fastnumbers; print(fastnumbers.try_float('8.6'))"
  ```

  Replace `VERSION` with the released version. This check does not uninstall
  or replace a package in the global Python environment.
