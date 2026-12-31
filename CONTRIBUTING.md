# Contributing to mbpoll

This guide is for mbpoll 1, which only receives fixes. New features go to mbpoll 2: see its [guide](https://github.com/epsilonrt/mbpoll/blob/v2/CONTRIBUTING.md) and its [roadmap](https://github.com/epsilonrt/mbpoll/blob/v2/ROADMAP.md).

First off, thank you for considering contributing to mbpoll! 🎉

## How to Contribute

### Reporting Bugs

- Check the [existing issues](https://github.com/epsilonrt/mbpoll/issues) to avoid duplicates.
- Use a clear and descriptive title.
- Describe the steps to reproduce the bug.
- Include your OS, mbpoll version (`mbpoll -V`), and any relevant logs.

### Suggesting Features

- Look at the [roadmap of mbpoll 2](https://github.com/epsilonrt/mbpoll/blob/v2/ROADMAP.md) first.
- Open a [discussion](https://github.com/epsilonrt/mbpoll/discussions): others can comment and vote.
- Explain the use case and why this feature would be useful.

### Pull Requests

1. **Fork** the repository.
2. **Create a branch** from `dev` (not `master`):
   ```bash
   git checkout dev
   git pull origin dev
   git checkout -b my-feature
   ```
3. **Make your changes** and commit with clear messages.
4. **Test your changes** — make sure the project builds on your platform.
5. **Push** your branch and open a PR **targeting `dev`**.

> ⚠️ **Important:** Pull requests for mbpoll 1 must target the `dev` branch.  
> PRs against `master` will not be accepted, as `master` is reserved for stable releases only.

### Coding Guidelines

- Follow the existing code style (C99, 2-space indentation).
- Keep commits focused — one logical change per commit.
- Update documentation if your change affects usage or options.

### Build Instructions

See the [README](README.md#build-from-source) for detailed build instructions.

Quick summary:

```bash
mkdir build
cd build
cmake ..
make
```

### Running Tests

```bash
cd build
ctest
```

## Branch Strategy

| Branch    | Purpose                          |
|-----------|----------------------------------|
| `master`  | Stable releases only             |
| `dev`     | Fixes of mbpoll 1, PR target     |
| `v2`      | Releases of mbpoll 2 only        |
| `v2-dev`  | mbpoll 2 development, PR target  |

## License

By contributing, you agree that your contributions will be licensed under the [GPL-3.0 License](COPYING).
