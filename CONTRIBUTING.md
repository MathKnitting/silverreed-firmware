# Contributing

Bug reports, ideas and pull requests are welcome. Use the [issue templates](https://github.com/MathKnitting/silverreed-firmware/issues/new/choose) for bugs and feature requests.

## Pull requests

1. Set up the project as described in the [development setup](https://mathknitting.github.io/silverreed-firmware/firmware/development/), including `uv run task init`, which installs the pre-commit hooks (clang-format).
2. Work on a branch, and open a pull request to `main`.
3. Write the commit messages with [Conventional Commits](https://www.conventionalcommits.org/): `fix:` for a bug fix, `feat:` for a new feature, `docs:`, `test:`, `refactor:`, `chore:`… They set the next version number when the pull request is merged, see [versions and releases](https://mathknitting.github.io/silverreed-firmware/firmware/releases/).
4. Before pushing, run the tests and the build:

   ```shell
   uv run task lint
   uv run task test
   uv run task build
   ```

The CI runs the same checks, plus clang-tidy, on each pull request: they must pass before it can be merged.

## Hardware

Changes to the board (KiCad files in `hardware/`) follow the silkscreen and placement rules of [hardware/README.md](hardware/README.md).

## License

By contributing, you agree that your contributions are distributed under the [GPL-3.0-or-later](LICENSE) license of the project.
