# Offline C++ Workstation Kit — Windows + WSL2

A self-contained preparation kit for a C++ developer who may lose internet access for weeks. It covers setup/diagnostics for Windows and Ubuntu/Debian WSL, offline documentation and book downloads, framework/source snapshots, package caches, and practical command guides.

**The ZIP contains scripts and guides, not several hundred gigabytes of pre-downloaded third-party software.** Run the scripts while connected to retrieve the resources you select. The scripts use official project/publisher sources where practical, preserve license notices, record checksums, and report failures.

## Start here (recommended order)

1. Extract this ZIP to a local folder.
2. Install/update your developer tools on Windows and WSL (commands below).
3. Download the core C++ reference library and free guides.
4. Download courseware/books and mirror the documentation websites you care about.
5. Cache the WSL APT package set and Windows installer packages.
6. Download only the optional frameworks/repositories you realistically use.
7. Export WSL and test everything with networking disabled.

## Contents

| Path | Purpose |
|---|---|
| `scripts/windows/Install-DevTools.ps1` | Installs/updates Git, CMake, Ninja, LLVM/Clang, Python, Doxygen, Graphviz, VS Build Tools, MSYS2, Zeal, and Kiwix JS Electron using winget/pacman. |
| `scripts/windows/Check-Cxx26.ps1` | Checks C++26 draft-mode acceptance and feature macros for Windows toolchains. |
| `scripts/windows/Cache-WinGetPackages.ps1` | Downloads selected Windows app installers with winget; does not install them. |
| `scripts/wsl/install-dev-tools.sh` | Installs C++/Linux development tools, man pages, Zeal (if available), documentation utilities, and compiler packages available from configured Ubuntu/Debian repositories. |
| `scripts/wsl/check-cxx26.sh` | Checks GCC `-std=c++26` and Clang draft mode, including versioned compilers. |
| `scripts/wsl/check-perf.sh` | Diagnoses WSL `perf` software events vs hardware counters without changing security/kernel settings. |
| `scripts/wsl/cache-apt-packages.sh` | Caches `.deb` files and APT indexes for the current distro/version/architecture. |
| `scripts/wsl/install-optional-frameworks.sh` | Installs available Boost, Qt6, OpenGL/Vulkan, protobuf/gRPC, and database development packages. |
| `scripts/download-library.py` | Downloads official/free books, course packs, compiler/debugger docs, framework sources, repo snapshots, and optional site mirrors. |
| `scripts/download-everything.sh` / `scripts/windows/Download-Everything.ps1` | One-command launcher for the full public/free book, documentation, and framework-source collection. |
| `scripts/download-kiwix.py` | Searches Kiwix's official OPDS catalog and downloads a specifically selected ZIM archive with resume and checksum verification. |
| `scripts/download-zeal-docsets.py` | Lists Kapeli/Dash feeds, downloads selected docset archives, extracts them, and can install them into Zeal's docset directory. |
| `guides/resource-downloads.md` | Exact commands for books, docsets, Kiwix, DevDocs, Qt, courses, and manual-only items. |
| `guides/manual-only-checklist.md` | Short list of the small number of steps that still require your input. |
| `CHANGELOG.md` | What's new in this expanded download edition. |
| `guides/paid-books-and-legal-copies.md` | Paid-book acquisition list and legal alternatives. |
| `guides/commands-linux-git-gdb-cmake.md` | Git, shell, GDB, CMake, sanitizers, Valgrind, perf, and binary-inspection commands. |
| `guides/commands-windows-git-gdb-cmake.md` | PowerShell, MSVC, Clang, Git, CMake, WSL, and Windows debugging notes. |
| `guides/offline-preparation.md` | Offline backup, packages, docs, frameworks, and recovery checklist. |
| `guides/learning-roadmap.md` | Offline curriculum and project prompts. |

## 1. Install/update developer tools

### Windows (elevated PowerShell)

```powershell
Set-ExecutionPolicy -Scope Process Bypass -Force
.\scripts\windows\Install-DevTools.ps1
.\scripts\windows\Check-Cxx26.ps1
```

Skip Visual Studio or MSYS2 if you don't need them:

```powershell
.\scripts\windows\Install-DevTools.ps1 -SkipMSYS2 -SkipVisualStudio
```

For a portable installer cache (does not install the packages):

```powershell
.\scripts\windows\Cache-WinGetPackages.ps1 -Output E:\Offline\winget-cache
```

**MSVC warning:** this downloads ordinary winget installers only. It does not create an offline Visual Studio installation. To preserve MSVC, Windows SDK and C++ workload installers, use Visual Studio Installer's **Create a local layout** workflow; details are in `guides/resource-downloads.md`.

### WSL (Ubuntu/Debian)

```bash
chmod +x scripts/wsl/*.sh
./scripts/wsl/install-dev-tools.sh
./scripts/wsl/check-cxx26.sh
./scripts/wsl/check-perf.sh
```

Optional frameworks:

```bash
./scripts/wsl/install-optional-frameworks.sh
```

## 2. Download books, documentation, frameworks, and source code

### Core C++/systems library

WSL:

```bash
python3 scripts/download-library.py \
  --profile core \
  --output "$HOME/offline-cpp-kit/library"
```

Windows PowerShell:

```powershell
py .\scripts\download-library.py --profile core --output "$env:USERPROFILE\offline-cpp-kit\library"
```

### Books and course packs + offline website mirrors

The one-command wrapper is the easiest option. It downloads all three profiles (core, learning and frameworks), the Boost/Qt source archives, the regular source repositories and bounded documentation mirrors:

WSL:

```bash
./scripts/download-everything.sh --output "$HOME/offline-cpp-kit/library"
```

Windows PowerShell:

```powershell
Set-ExecutionPolicy -Scope Process Bypass -Force
.\scripts\windows\Download-Everything.ps1 -Output "E:\Offline\library"
```

For the much larger LLVM/Clang, GCC, Linux-kernel and related source trees, add `-IncludeLargeRepos` (allow many additional GB):

```powershell
.\scripts\windows\Download-Everything.ps1 -Output "E:\Offline\library" -IncludeLargeRepos
```

You can also run a narrower learning-only selection:

```bash
python3 scripts/download-library.py --profile learning --mirror-sites --output "$HOME/offline-cpp-kit/library"
```

The learning collection includes author/publisher-hosted free resources such as *The Linux Command Line* (Seventh Internet Edition), *Adventures with the Linux Command Line*, *Computer Science from the Bottom Up*, *Basic Computer Architecture*, *Computer Networks: A Systems Approach* (7th-edition working draft), Springer open-access operating-systems chapters, *Operating System in 1,000 Lines*, Dive into Systems, MIT OCW 6.033, *The Missing Semester*, Nand2Tetris project files/simulator source, Linux From Scratch, and Beej's guides. OSTEP's web chapters are intentionally not mirrored because the authors request direct linking; the full compiled PDF is a paid convenience copy.

### Optional framework source packages

```bash
python3 scripts/download-library.py \
  --profile frameworks \
  --include-large \
  --output "$HOME/offline-cpp-kit/library"
```

### Full selection (can be several GB)

```bash
python3 scripts/download-library.py \
  --profile all \
  --include-large \
  --large-repos \
  --mirror-sites \
  --mirror-max-pages 700 \
  --output "$HOME/offline-cpp-kit/library"
```

`--large-repos` adds LLVM/Clang, GCC, Linux kernel, gRPC, Protocol Buffers, SDL, GLFW, and Vulkan docs source repositories. These are optional and can consume many gigabytes. Read `guides/resource-downloads.md` before using the full profile.

Useful options:

```bash
# Preview without network access or downloads.
python3 scripts/download-library.py --profile all --dry-run --no-discovery

# Documents only, no Git repository clones.
python3 scripts/download-library.py --profile all --no-repos

# Skip live current-version discovery; use pinned fallback URLs.
python3 scripts/download-library.py --profile core --no-discovery
```

The downloader creates `RESOURCE-MANIFEST.json`, `SHA256SUMS`, and (when needed) `DOWNLOAD-FAILURES.txt`. Rerun the same command to retry failed items. A hash proves that a file has not changed since you hashed it; it is not a publisher signature.

### What the downloader covers

- C++: cppreference offline HTML snapshot, C++ Core Guidelines and working-draft source + Eel C++ draft HTML mirror, GCC manuals and selected C++ library reference docs.
- Systems/networking: Beej's free guides, Linux From Scratch, The Linux Command Line + its supplement, Computer Networks: A Systems Approach (7E + prior book source), GDB/LLVM/Clang/Valgrind/strace documentation mirrors, Vulkan specification, CMake offline help, SQLite docs/source.
- Books/courseware: Pro Git, Crafting Interpreters source/site, Dive into Systems, The Missing Semester, MIT OCW 6.033 course pack, Nand2Tetris project files/simulator source, Springer OS chapters, OSTEP code, xv6, algorithms reference.
- C++ components/frameworks: fmt, spdlog, Boost, Asio, Abseil, Catch2, GoogleTest, nlohmann/json, CLI11, doctest, range-v3, Dear ImGui, vcpkg, Conan, Qt source, protobuf/gRPC, SDL, GLFW; plus Ninja, hyperfine, ripgrep, fd, fzf, jq, tldr pages and FlameGraph source.
- Language docs: current Python HTML docs archive where the official download page exposes it.

Commercial textbooks such as CS:APP, TLPI, Effective Modern C++, C++ Concurrency in Action, DDIA, and TCP/IP Illustrated are **not** downloaded from unofficial mirrors. See the legal book guide for purchase/library routes and free alternatives.

## 3. Zeal, DevDocs, and Kiwix setup

- **Zeal:** use `python3 scripts/download-zeal-docsets.py --list` to see available feed names, then fetch selected compatible docsets with `--names C++,CMake,Git,Python_3 --install`. See `guides/resource-downloads.md` for terms and examples.
- **DevDocs:** enable docs, install them for offline use, click Export all, and keep the export separately. Browser storage may be evicted, so do not rely on cache alone.
- **Kiwix:** install the reader, then use `scripts/download-kiwix.py --query wikipedia --lang eng` to list archives. Re-run with `--download EXACT_SLUG` to fetch a chosen ZIM with a checksum. Installing the reader alone gives you no content.

Detailed steps and caveats: `guides/resource-downloads.md`. The short remaining manual-task list is `guides/manual-only-checklist.md`.

## 4. Cache WSL packages

Run in WSL after `apt-get update`:

```bash
./scripts/wsl/cache-apt-packages.sh --output "$HOME/offline-cpp-kit/apt-cache"
# Add Boost, Qt, graphics/Vulkan, gRPC and DB headers when needed:
./scripts/wsl/cache-apt-packages.sh --include-frameworks --output "$HOME/offline-cpp-kit/apt-cache-frameworks"
```

Keep `PLATFORM.txt` with the cache. The `.deb` files are tied to the distro release and CPU architecture. A full WSL export is the most reliable backup of installed packages and configuration.

## 5. WSL export (important)

From Windows PowerShell:

```powershell
wsl --list --verbose
wsl --shutdown
wsl --export Ubuntu E:\Offline\Ubuntu-backup.tar
```

Replace `Ubuntu` with the exact distribution name shown by `wsl --list --verbose`. Test import/restore instructions before you depend on this backup.

## C++26 support caveat

A compiler accepting `-std=c++26`, `-std=c++2c`, or `/std:c++latest` does not mean it implements all of C++26. The probes test mode acceptance and a small set of feature macros only. Check compiler feature tables and compile the exact features your projects need. Save the live feature-status pages while online:

- GCC: <https://gcc.gnu.org/projects/cxx-status.html>
- Clang: <https://clang.llvm.org/cxx_status.html>
- MSVC: <https://learn.microsoft.com/cpp/overview/visual-cpp-language-conformance>

## WSL `perf` caveat

WSL may expose software profiling events but not the hardware PMU counters expected by `perf`. The included diagnostic distinguishes these cases. Do not change kernel lockdown, perf security settings, or boot options blindly. Use Callgrind/Cachegrind, Heaptrack, Hyperfine, GDB, and sanitizers when hardware sampling is unavailable.

## Final offline validation

Disconnect networking and check that you can open references, build a fresh project from cached dependencies, debug with GDB, run sanitizers/Valgrind, read PDFs/HTML/docsets/ZIM files, and restore your WSL distribution. Keep at least two independent copies of the library and system backups.
