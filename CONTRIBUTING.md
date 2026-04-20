# Contributing to retroWAP

Thanks for your interest in contributing. This project is open to any contribution size, from typo fixes to new features.

## Quick Start
1. Fork and clone the repo.
2. Install Qt (6.x preferred) and ensure CMake can find it.
3. Configure and build:

```bash
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON
cmake --build build
```

4. Run tests:

```bash
ctest --test-dir build --output-on-failure
```

## Qt Dependency
This project depends on Qt (Widgets + Network). Make sure you comply with Qt licensing terms for your use case (open-source or commercial). If CMake cannot find Qt, set `Qt6_DIR` (or `Qt5_DIR`) to the Qt CMake package directory and reconfigure.

## Code Style
- C++17
- Prefer clear, small functions and avoid unnecessary abstractions.
- Match the existing project style (headers in `app/` and `core/`, Qt idioms).

## Submitting Changes
- Keep PRs focused and self-contained.
- Include tests when you change behavior.
- Update documentation if you change user-facing functionality.

By submitting a contribution, you agree that your work is licensed under the project license.
