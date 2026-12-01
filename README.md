## Project Name: ELF Binary Inspector

## Selected Project: Project 3

## Team Members:
* Brigham Byerly - A02341136 - a02341136@usu.edu
* Ethan Bates - A02285727 - e.bates@usu.edu

**Team Leader**
Brigham Byerly

## Build Instructions:
1. Navigate to the root of the repository.
2. Run ``` ./build.sh ``` in the terminal.

* Note: If on Windows, run ```build.bat``` instead

## Run Instructions:

The run script runs the inspector against a `sample.elf` file that is included in this repo.

1. Navigate to the root of the repository.
2. Run ``` ./run.sh ``` in the terminal.

* Note: If on Windows, run ```run.bat``` instead


## Tests

The tests require Python 3, Git, and a C++20 compiler. The unit tests use Google Test; CMake uses an installed copy if available, or downloads Google Test 1.15.2 from GitHub on the first build. The integration tests use Python’s built-in `unittest` framework. From the repository root, run:

```sh
./build.sh
ctest --test-dir build --output-on-failure
```

For Visual Studio or another multi-configuration generator on Windows, run:

```bat
build.bat
ctest --test-dir build -C Debug --output-on-failure
```

`-C Debug` selects the configuration built by `build.bat`. If you build another configuration, pass its name to both `cmake --build build --config <configuration>` and `ctest --test-dir build -C <configuration>`. To build without the tests or Python, configure CMake with `-DBUILD_TESTING=OFF`.
