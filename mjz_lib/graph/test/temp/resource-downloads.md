# Offline books, documentation, docsets, and framework downloads

This is the expanded resource plan for the Offline C++ Workstation Kit. The downloader uses Python's standard library and works in Windows PowerShell and Ubuntu/Debian WSL.

## 1. Download the free/official materials automatically

Run from the extracted kit directory. The easiest route is the all-in-one launcher:

WSL:

```bash
./scripts/download-everything.sh --output "$HOME/offline-cpp-kit/library"
```

Windows PowerShell:

```powershell
Set-ExecutionPolicy -Scope Process Bypass -Force
.\scripts\windows\Download-Everything.ps1 -Output "E:\Offline\library"
```

Add `-IncludeLargeRepos` to also clone the LLVM/Clang, GCC, Linux-kernel and related source trees (many additional GB).

By default this selects all core, learning and framework downloads, includes the Boost/Qt source archives, clones the smaller/medium repositories, and mirrors selected documentation sites. It does not clone enormous LLVM/GCC/Linux-kernel repositories unless explicitly requested:

```bash
# Optional multi-gigabyte repositories:
./scripts/download-everything.sh --large-repos

# If your connection/storage is limited:
./scripts/download-everything.sh --no-repos --no-mirrors
```

Run `--dry-run` to preview the files without downloading. The launcher can be rerun after an outage of connectivity; complete downloads are kept and interrupted file transfers use HTTP Range resume where the server supports it.

### Core C++ reference library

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

Core includes the cppreference HTML snapshot, Beej's free C/C++/networking/Git guides, GCC documentation, the CMake QtHelp reference, SQLite documentation (when discovered), and shallow snapshots of useful C++ libraries and tools such as fmt, spdlog, Catch2, GoogleTest, JSON for Modern C++, Asio, Abseil, vcpkg, Conan, and the C++ Core Guidelines.

**cppreference caveat:** the downloadable HTML book is an unofficial snapshot dated 2025-02-09. It is useful for C++20/23 and much standard-library lookup, but it is not a complete or current C++26 reference. Keep the compiler support tables and a C++ working-draft source snapshot as separate references.

### Books and course material that is officially free to download

```bash
python3 scripts/download-library.py \
  --profile learning \
  --mirror-sites \
  --output "$HOME/offline-cpp-kit/library"
```

This adds the Linux From Scratch book, MIT OCW 6.033 course pack (the ZIP excludes videos), free Beej guides, Crafting Interpreters source, OSTEP teaching code, xv6, cp-algorithms, and an offline copy of the Dive into Systems single-page textbook where the official site is reachable.

The `--mirror-sites` option also attempts bounded, same-host documentation mirrors for the Eel C++ working draft, Dive into Systems, Pro Git, Crafting Interpreters, Computer Networks: A Systems Approach, The Missing Semester, LLVM/Clang, Valgrind and strace documentation, and the GDB manual. It is intentionally restricted to those hosts and path prefixes. A site may change its layout; any failures are written to `DOWNLOAD-FAILURES.txt`.

### Framework source packages

```bash
python3 scripts/download-library.py \
  --profile frameworks \
  --include-large \
  --output "$HOME/offline-cpp-kit/library"
```

This selects large optional source packages such as Boost and Qt in addition to the Vulkan specification and SQLite sources. Qt's full source archive is hundreds of MB and is source code, not a prebuilt Windows or Linux SDK. Only download it if you actually expect to use Qt or need to build it yourself.

### Everything, including very large Git repositories

```bash
python3 scripts/download-library.py \
  --profile all \
  --include-large \
  --large-repos \
  --mirror-sites \
  --mirror-max-pages 700 \
  --output "$HOME/offline-cpp-kit/library"
```

`--large-repos` adds the LLVM/Clang monorepo, GCC, Linux kernel, gRPC, Protocol Buffers, SDL, GLFW, and Vulkan-Docs. These can consume many gigabytes and are not needed for ordinary C++ development. Use this only with ample space and a stable connection.

Other useful options:

```bash
# Show the plan without downloading; suppresses dynamic version discovery.
python3 scripts/download-library.py --profile all --dry-run --no-discovery

# No repository clones (documents only).
python3 scripts/download-library.py --profile all --no-repos

# Avoid live version checks; use the pinned fallback URLs in the script.
python3 scripts/download-library.py --profile core --no-discovery
```

The script preserves completed files, writes `RESOURCE-MANIFEST.json`, records Git commit IDs, creates `SHA256SUMS`, and lists failed items in `DOWNLOAD-FAILURES.txt`. Re-run the same command to retry missing files. SHA256 checks detect corruption after download; they do not prove publisher authenticity unless compared with a publisher-provided signed checksum.

The learning profile now includes additional legal/free systems and architecture reading: *Computer Science from the Bottom Up* (PDF + EPUB, CC BY-SA), *Basic Computer Architecture* v3.09 (author-hosted PDF, CC BY-ND 4.0), and the 2026 Springer open-access chapters for *Operating System Basics and Practice*. The `--mirror-sites` option also includes *Operating System in 1,000 Lines* (CC BY 4.0) and the Dive into Systems book. Keep each book's attribution and license page with the file. It also downloads *The Linux Command Line* (Seventh Internet Edition) and *Adventures with the Linux Command Line* from the author's free-download page, and clones/mirrors *Computer Networks: A Systems Approach* (the 7th-edition working draft is CC BY 4.0), *The Missing Semester* course, and the Nand2Tetris projects/simulator source. The Nand2Tetris official Java desktop suite is a separate download link from its website; the guide below explains that remaining manual step.

## 2. Install the offline documentation browser and knowledge readers

### Zeal (recommended for API lookups)

The Windows installer script now includes Zeal. In Ubuntu/Debian WSL the package is attempted if it exists in your configured repositories.

After installing Zeal, you can either use its built-in **File → Docset Library** and click Download, or automate the feed download/extraction with the included helper:

```bash
# List exact available feed names (no docsets downloaded).
python3 scripts/download-zeal-docsets.py --list

# Use exact names from that list; examples may differ by feed index revision.
python3 scripts/download-zeal-docsets.py --names "C++,CMake,Git,Python_3,Boost,SQLite" --install
```

PowerShell:

```powershell
py .\scripts\download-zeal-docsets.py --list
py .\scripts\download-zeal-docsets.py --names "C++,CMake,Git,Python_3" --install
```

If Zeal uses a custom data location on your machine, set it explicitly with `--docsets-dir "/path/to/docsets"` (PowerShell accepts a Windows path too).

The helper clones the small public Kapeli feed index, downloads only explicitly selected docsets, stores original `.tgz` archives and SHA256 checksums, and optionally copies extracted `.docset` bundles into Zeal's usual docsets directory. Run `--list` first: the names vary (for example, Python may be `Python_3`). Some Kapeli-hosted docsets are permitted only for personal use or while using Dash/Zeal; keep them in Zeal and respect the terms in the feed repository. If a particular docset is unavailable, use Zeal's built-in Docset Library.

Search with prefixes, for example `cpp:vector`, `cmake:find_package`, or `python:dict`. Back up the `zeal` output directory and Zeal's docset data directory before the outage.

### DevDocs (browser-based alternative)

1. While online, open <https://devdocs.io/>
2. Open Preferences and enable the documentation you care about.
3. Open the Offline page and choose **Install all** (or install each selected document individually).
4. Choose **Export all** and save the exported file to the external drive.
5. Enable persistent storage in the browser. The browser may otherwise evict cached data when disk space is low.
6. Test the app after disconnecting. DevDocs' offline storage uses browser IndexedDB/service-worker storage, so keep the export as a separate backup.

DevDocs is useful for web/API documentation; it does not replace cppreference, compiler manuals, or Zeal's broader C++ docset coverage.

### Kiwix (Wikipedia and curated ZIM libraries)

The Windows installer script includes Kiwix JS Electron. To search the official OPDS catalog and download a selected archive without guessing URLs, use the included helper:

```bash
# Search/list; downloads nothing.
python3 scripts/download-kiwix.py --query wikipedia --lang eng

# Search Persian Wikipedia candidates.
python3 scripts/download-kiwix.py --query wikipedia --lang fas

# Copy an exact slug shown in the output and download it (asks for confirmation).
python3 scripts/download-kiwix.py --query wikipedia --lang eng --download EXACT_SLUG
```

PowerShell uses `py` instead of `python3`:

```powershell
py .\scripts\download-kiwix.py --query wikipedia --lang eng
```

The helper reads the archive URL, size and checksum from Kiwix's OPDS/Metalink catalog, refuses downloads above 4 GiB by default, supports resume, and verifies the catalog's checksum where available. Add `--force-large` only after checking free disk space. Other useful searches: `wikibooks`, `wiktionary`, `project gutenberg`, `stack overflow`, and `wikipedia`. English Wikipedia `nopic` usually needs less storage than `maxi`; Persian Wikipedia may have fewer flavor choices. Catalog names/flavors change, so inspect the live result list first.

Do not assume that installing the Kiwix app downloads any content: the ZIM files are separate. Open each ZIM once before disconnecting and confirm it is indexed.

## 3. Additional course material to download manually

### Nand2Tetris desktop tools (one manual download)

The automated downloader clones the official project files and legacy simulator source. The official site also offers a ready-to-run Java desktop software suite as a Google Drive ZIP. Download that ZIP from <https://www.nand2tetris.org/software>, extract it, and keep the `projects/` and `tools/` directories together. Test the Hardware Simulator, CPU Emulator, VM Emulator, Assembler, and Jack Compiler before going offline. The official site describes the tools and course material as free/open source for non-profit use; the companion textbook *The Elements of Computing Systems* is a separate book.

### Operating Systems: Three Easy Pieces (OSTEP)

The authors provide a free chapter-by-chapter online edition, but specifically ask readers to link to those chapters rather than mirror them locally. The compiled, indexed DRM-free PDF is a paid convenience edition. Do not scrape or mirror the chapter pages with this kit. While connected, save the site's link in your bookmarks and obtain the PDF through the authors' purchase page if you want a complete offline file. The included `ostep-code` repository is exercises/teaching code, not the book.

### Stanford Engineering Everywhere

The site explicitly provides downloadable PDFs/course packs and downloadable MP4 lecture videos:

1. Open <https://see.stanford.edu/>.
2. Pick courses relevant to systems, algorithms, databases, networking, security, or math.
3. Download each course's ZIP of non-video content.
4. Download the lecture MP4s individually using the course page's download links.
5. Save the course title, version/date, and any license/readme with the content.

### MIT OpenCourseWare

The script downloads MIT 6.033 Computer System Engineering's non-video course ZIP. Open its extracted `index.html`; PDFs/code/data are under `static_resources`. The videos are separate and should only be added if you have the storage/bandwidth.

Other relevant OCW courses can be downloaded using each course's **Download Course** ZIP button. Prefer the course pack over scraping each PDF separately.

## 4. Download technical docs that are distributed with tools

### Qt

If you use Qt, a source archive alone is not a complete offline Qt development environment.

1. Run the official Qt Online Installer while online and sign into your Qt account if required.
2. Select the exact Qt version, compiler kit, Qt Creator, and modules used by your projects.
3. In the component selector, expand **Documentation** and select the Qt reference documentation.
4. Complete the installation and verify Qt Creator opens a local example and Help pages work with the network disabled.
5. Keep the installer/cache and license information. Review the license obligations for the Qt modules you use (LGPL/GPL/commercial terms differ by module and use case).

The script's optional `qt-everywhere-src` package is source code only. It is not a replacement for the official binary SDK.

### Windows Visual Studio / MSVC

For a truly offline MSVC install, use Visual Studio Installer's **Create a local layout** workflow and select the C++ workload plus the Windows SDK you need. A small bootstrapper downloaded by itself is not an offline layout. Preserve the entire layout directory and its catalog files on external storage. The exact layout arguments and component IDs can change with Visual Studio releases; follow the current Microsoft Visual Studio layout instructions from the official docs before the outage.

### WSL APT

The existing `scripts/wsl/cache-apt-packages.sh` downloads Debian package archives for the current distro/version/architecture. Run it from WSL after `apt-get update`; save the generated `PLATFORM.txt` together with the package cache. Do not assume Ubuntu 24.04 `.deb` files can be installed on Debian or Ubuntu 22.04.

## 5. Paid textbooks: obtain only legitimate copies

The downloader deliberately does **not** search file-sharing sites or fetch unauthorized PDFs. These books are worth owning, but purchase/download them from the publisher or an authorized store, or use a library copy. When an authorized DRM-free ebook is offered, keep that exact personal copy on your offline drive.

- *Computer Systems: A Programmer's Perspective* (CS:APP) — publisher/author course materials and authorized ebook/print options. The freely accessible course materials are not the same thing as a complete book PDF.
- *The Linux Programming Interface* — publisher/author purchase or library access.
- *Effective Modern C++* — publisher/authorized ebook or print.
- *C++ Concurrency in Action* — publisher/authorized ebook or print.
- *Designing Data-Intensive Applications* — publisher/author authorized ebook or print.
- *Operating Systems: Three Easy Pieces* — the authors' current complete ebook offer is paid; the `ostep-code` repository in this kit is teaching code, not the complete book.
- *TCP/IP Illustrated* — publisher/authorized ebook or print.

Free alternatives already covered by this kit include Beej's guides, the Linux From Scratch book, Dive into Systems, MIT OCW 6.033, Pro Git, GCC/GDB manuals, cppreference, and selected source repositories.

## 6. Final offline test

1. Disconnect Wi-Fi/Ethernet.
2. Open every PDF/HTML/docset/ZIM you downloaded.
3. Search `std::vector` in cppreference/Zeal, `pthread_create` in man pages, and a CMake command in the CMake docs.
4. Build one CMake project using cached dependencies only.
5. Debug it with GDB and run ASan/UBSan/Valgrind.
6. Confirm the Qt/Visual Studio/Python/Zeal/Kiwix apps launch without requiring sign-in or an online activation check.
7. Make a second copy of the complete library, package cache, project dependencies, and WSL export.
