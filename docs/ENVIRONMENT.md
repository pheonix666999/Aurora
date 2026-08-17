# Development environment inspection

Initial inspection date: 2026-07-14 (Asia/Karachi)

Last verified: 2026-08-17 (Asia/Karachi)

| Item | Actual result |
|---|---|
| Operating system | Windows 11, build 26100 (x64 host) |
| PowerShell | Windows PowerShell 5.1.26100.8737 |
| Git | 2.50.0.windows.1 |
| Repository | Git repository with published history |
| Git remotes | `origin` configured for the GitHub repository |
| CMake | 4.4.0 |
| Visual Studio 2022 | Visual Studio Build Tools 2022 17.14 |
| MSVC x64 | Installed through Visual Studio Build Tools |
| Windows SDK | 10.0.26100.0 |
| Ninja | Installed and available on `PATH` |
| Inno Setup | Not installed / not on `PATH` |
| GitHub CLI | 2.97.0 installed; repository publishing uses the connected GitHub app and SSH remote |
| JUCE source | Not initially present. An ignored temporary API-audit clone was fetched successfully at JUCE 8.0.14 commit `2cdfca8feb300fb424002ba2c2751569e5bacb64`; CMake FetchContent is pinned to the same commit. |
| VST3 validator | Not found |
| JUCE AudioPluginHost | Not found |
| RadioBOSS | Not found |
| NextKast | Not found |
| REAPER | Not found |
| Other VST3 test host | None found |

## Current verification boundary

Local Windows CMake configuration, Release compilation, and automated tests now run successfully. The GitHub workflows provide clean Windows and macOS build environments and provision Inno Setup on Windows.

The VST3 validator, named broadcast hosts, macOS hardware, Developer ID signing, Apple notarization, and formal listening/performance QA are still unavailable locally. Their results are not inferred from compilation or unit tests.
