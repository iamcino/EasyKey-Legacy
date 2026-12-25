# Build EasyKey yourself

[Tiếng Việt](BUILD.md) · **English**

You can build EasyKey yourself instead of downloading a release. How the program runs is in the [design document](DESIGN.en.md).

**Build on your PC**

1. Install Visual Studio with the **Desktop development with C++** workload and the **v145** toolset. `EasyKey.vcxproj` sets `PlatformToolset` to `v145` and `LanguageStandard` to `stdcpp23`. Visual Studio 2022 only has the v143 toolset, so it cannot build this tree. Visual Studio 2026 includes that toolset.
2. Get the source: `git clone https://github.com/iamcino/EasyKey-Legacy.git`, or Code › Download ZIP on GitHub.
3. Open `Sources/EasyKey/win32/EasyKey/EasyKey.sln`. Choose the `Release` configuration and the `x64` platform, then Build › Build Solution.
4. The exe is at `Sources/EasyKey/win32/EasyKey/x64/Release/EasyKey.exe`.

Or, from that Visual Studio's Developer PowerShell:

```
msbuild Sources\EasyKey\win32\EasyKey\EasyKey.sln -p:Configuration=Release -p:Platform=x64
```

**Build on GitHub, with nothing to install**

Fork the repository. Open a pull request to your fork's `master` and the MSBuild workflow runs only what the change needs: the engine tests (Windows, and Linux under ASan/UBSan) for engine changes, a build of `EasyKey.exe` for app changes, no build for documentation. The map is in `tools/ci_changes.py`. Open the Actions tab, open the run, and download the artifact named `EasyKey`.

Pushing a tag does not publish a release. A release is published only when the workflow is run by hand on `master`: Actions › MSBuild › Run workflow. That run creates the tag from `versionName` in `version.json` (`1.5.1` in this tree) and publishes the release. The release is signed. An ordinary build artifact is not.

**Run the engine tests**

You need [CMake](https://cmake.org) and a C++ compiler. These commands work on Windows and on Linux:

```
cmake -S Sources/EasyKey/tests -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

A build of your own does not carry the release signature, so you may see the warning described in [Windows warnings](../README.en.md#windows-warnings).
