# Building Melee Splash

Use Windows x64, Visual Studio's x64 Developer Command Prompt, the MSVC C++
toolchain and Windows SDK (including `ml64` and `rc`), CMake 3.28 or newer,
and Ninja. The project requires C++20 and builds the optimized Release DLL
with the static Release runtime. CMake also builds the assembly adapter and
the embedded installation rows, localization and version resources.

Validated toolchain: Visual Studio 18, MSVC 19.51.36260, Windows SDK
10.0.26100.0, CMake 4.3.1-msvc1 and Ninja 1.13.2.
All twelve standalone test groups pass for release 1.4.8.

## Dependency

Official PluginSDK **0.5.0**, commit
`8d6bf3633554800f0f870d9ae84fc1935ce223a3`, **Plugin ABI 5**.
CMake downloads the immutable public source archive when configuring.
No Git metadata, game installation, game launch, private capture or existing
build folder is required to build from an exported source tree.

For an offline build, extract that same SDK revision separately and append
`-DMELEE_SPLASH_SDK_ROOT="C:/path/to/PluginSDK"` to the configure command.
The SDK version and ABI header are checked during configuration.

## Commands

Run from the source directory in the x64 Developer Command Prompt:

```console
cmake --preset windows-x64-release
cmake --build --preset windows-x64-release
ctest --preset windows-x64-release
cpack --preset windows-x64-release
```

Build, generated dependency and packaging output goes outside the source
tree under `../build/d2rl-melee-splash/windows-x64-release/`.
`build-plugin.cmd <SDK path> [build directory]` is a compatibility wrapper
around this same CMake project. It does not contain separate compiler rules.

## Tests and limitations

The native capture suite runs the production capture and secondary-hit code
with fake units and native-service stubs. A small Windows x64 call adapter
exercises the validated call-site return-address gate without loading or
launching D2RLoader or the game. Cases cover prepared skill packets, normal
pre-critical capture preference, conversions, critical damage, per-target
defenses, poison copies, configuration modes, rejected hits and recursion.
The suite also executes the verified native used-skill getter against fake
skill lists whose first learned skill, selected skill and executing skill
differ. Regression cases cover rejected requests, fallback normal attacks
and successful skills whose last mana has already been paid.
No copyrighted game files or captures are test dependencies.

These tests verify the capture mechanics. Actual skill animations, combat
delivery and lifecycle behavior require a player-run game test. Byte/layout
validation remains mandatory at runtime. Optional comparison against a
privately supplied executable capture is a compatibility check, not a
normal build or test prerequisite; never distribute that capture.

## Packaging

CMake install/CPack rules own the runtime inventory: the Release DLL under
`d2rloader/plugins/` and documentation/licenses under its `d2rl-melee-splash/`
subfolder. Generated default TOMLs, installation tokens, user data, tests and
build tooling are excluded from the runtime ZIP. CPack's source configuration
includes the maintained project and tests, excludes Git/local preset data,
and uses one versioned top-level folder. Public releases additionally require
the clean-source build, release manifest and checksums described by the
project's release workflow.
