# NxV: rules for working on this repository

## Commits

- Use [Conventional Commits](https://www.conventionalcommits.org):
  `<type>(<optional scope>): <summary>`, with the summary in the imperative and
  no final period, e.g. `feat(histogram): choose the colour space of the channels`
  or `ci: run on pushes to main only`.
  Types: `feat`, `fix`, `perf`, `refactor`, `test`, `docs`, `build`, `ci`,
  `chore`, `style`, `revert`. Mark breaking changes with `!` after the type
  and a `BREAKING CHANGE:` footer.
- One logical change per commit; explain the why in the body when it is not
  obvious.

## Review fixes

A fix for a problem found in review goes into the commit that introduced the
problem, not into a new commit on top:

```sh
git commit --fixup=<sha of the commit with the problem>
git rebase -i --autosquash <sha>~1    # or: GIT_SEQUENCE_EDITOR=: git rebase -i --autosquash <sha>~1
```

Each commit must stay correct on its own (it builds and its tests pass).
Rewriting history that is already on `origin/main` needs a force push: ask
before doing it.

## Merging

- Merge into `main` with fast-forward only: `git merge --ff-only <branch>`.
  Never create merge commits. If the fast-forward is refused, rebase the branch
  on `main` first.
- CI (`.github/workflows/build.yml`) runs on pushes to `main`, `v*` tags and
  pull requests. On another branch, start it with
  `gh workflow run build.yml --ref <branch>`.
