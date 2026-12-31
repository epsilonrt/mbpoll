# Contributing to mbpoll 2

This branch is for version 2. For mbpoll 1, see the [guide of the `master` branch](https://github.com/epsilonrt/mbpoll/blob/master/CONTRIBUTING.md).

First off, thank you for considering contributing to mbpoll! 🎉

## How to Contribute

### Reporting Bugs

- Check the [existing issues](https://github.com/epsilonrt/mbpoll/issues) to avoid duplicates.
- Use a clear and descriptive title.
- Describe the steps to reproduce the bug.
- Include your OS, mbpoll 2 version (`mbpoll2 -V`), and any relevant logs.
- If mbpoll 1 behaves differently, give the result of both. The expected differences are in the [roadmap](ROADMAP.md#differences-from-mbpoll-1).

### Suggesting Features

- Look at the [roadmap](ROADMAP.md) first.
- Open a [discussion](https://github.com/epsilonrt/mbpoll/discussions): others can comment and vote.
- Explain the use case and why this feature would be useful.

### Testing a Platform

Reports are welcome even when everything works. The [roadmap](ROADMAP.md#platforms) lists the platforms we do not have, and the [README](README.md#test-your-platform) gives the command that writes the report.

### Pull Requests

1. **Fork** the repository.
2. **Create a branch** from `v2-dev` (not `v2`):
   ```bash
   git checkout v2-dev
   git pull origin v2-dev
   git checkout -b my-feature
   ```
3. **Make your changes** and commit with clear messages.
4. **Test your changes** on your platform:
   ```bash
   git submodule update --init --recursive
   cmake -S . -B build
   cmake --build build --parallel
   ctest --test-dir build --output-on-failure
   ```
5. **Push** your branch and open a PR **targeting `v2-dev`**.

> ⚠️ **Important:** Pull requests for version 2 must target the `v2-dev` branch.  
> PRs against `v2` will not be accepted, as `v2` is reserved for releases only.

### Coding Guidelines

- Follow the existing code style (C++17, 2-space indentation).
- The code is made of small classes with one role each: see the [architecture](doc/architecture.md).
- Keep commits focused — one logical change per commit.
- Update documentation if your change affects usage or options.
- Keep the options of mbpoll 1 compatible.
- What concerns the protocol, the connection or the JSON files belongs to [libmodbuspp](https://github.com/epsilonrt/libmodbuspp).

## Branch Strategy

| Branch    | Purpose                                   |
|-----------|-------------------------------------------|
| `v2`      | Releases of version 2 only                |
| `v2-dev`  | Development of version 2, PR target       |
| `master`  | Stable releases of mbpoll 1 only          |
| `dev`     | Fixes of mbpoll 1, PR target              |

## License

By contributing, you agree that your contributions will be licensed under the [GPL-3.0 License](COPYING).
