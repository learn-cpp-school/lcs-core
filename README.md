# LCS Core

The core library powering **Learn C++ School** (LCS).

It provides the application-independent logic used to load, validate, and execute LCS package. The project is designed to keep the learning engine separate from the user interface and package itself.

## Features

* Package loading and validation
* Exercise, quizz and lesson management
* Progress, settings and toolchains save
* Platform-independent core logic
* Events and user inputs management
* Plugin logic
* Abstraction of platform specific features

## Project structure

The core is intentionally independent from the LCS application(s) and packages.

- [lcs-core](https://github.com/learn-cpp-school/lcs-core) ← this repository (LCS core)
- [lcs-plugin](https://github.com/learn-cpp-school/lcs-plugin) ← LCS plugin
- [lcs-package](https://github.com/learn-cpp-school/lcs-package) ← LCS package(s)
- [lcs-console-application](https://github.com/learn-cpp-school/lcs-console-application) ← LCS console application

## Package authenticity

Some LCS package(s) contains C++ source code that is compiled and executed locally by LCS applications.

Official packages are cryptographically signed and verified by the LCS applications before being processed. The signing key is kept private to prevent unauthorized or modified package from being distributed as official package.

## Building

The project uses CMake (3.20 minimum) and requires a C++23 comoiler. For example if using GCC and Ninja:

```bash
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build build
```

VSCode tasks are provided to configure and build the project but require using GCC and Ninja.

## License

The **LCS Core** is licensed under the PolyForm Noncommercial License 1.0.0.

Required Notice: Copyright (c) 2026 Sébastien Schutz (DevTigerart)

SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

See [LICENSE](LICENSE) for the complete license text.

Copyright © 2026 Sébastien Schutz (DevTigerart).
