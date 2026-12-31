# Small list of steps that still need you

The scripts automate ordinary files, Git repositories, package caches, and many docs. These few steps remain manual because they involve selecting huge content, browser storage, interactive installers, or paid/licensed material.

| Item | What to do | Why it is not fully automated |
|---|---|---|
| Zeal docsets | Run `python3 scripts/download-zeal-docsets.py --list`, then select exact names with `--names "C++,CMake,Git,Python_3" --install`. | The feed changes; several docsets have personal-use terms and you should select only what you want. |
| Kiwix archives | Search with `download-kiwix.py --query wikipedia --lang eng` or `--lang fas`, then pass the exact chosen slug to `--download`. | Some archives are tens/hundreds of GB; language, variant, and size are a deliberate choice. |
| DevDocs | Enable docs at https://devdocs.io/, use Offline → Install, then Export all. | Its offline data is browser storage; the export is produced by the app. |
| Nand2Tetris desktop suite | Download the official Java suite ZIP at https://www.nand2tetris.org/software and extract it. Projects and simulator source are already cloned by the script. | The official ready-to-run suite is served through Google Drive. |
| Qt binary SDK | Use the official Qt installer and select your Qt version, compiler kit, Creator, modules, and documentation. | Qt's source archive is not a prebuilt SDK; module licensing and platform kits vary. |
| MSVC offline layout | In Visual Studio Installer choose Create a local layout; include the C++ workload and Windows SDK. | A normal installer bootstrapper is not a self-contained Visual Studio offline layout. |
| Stanford videos | Download the MP4s individually from the specific Stanford Engineering Everywhere course pages; course PDFs/materials are also linked there. | Courses have different media links and video sizes. MIT 6.033 non-video course ZIP is already in the automated collection. |
| Paid textbooks | Download your authorized ebook or use a library copy. See `paid-books-and-legal-copies.md`. | The kit intentionally does not fetch pirated copies. OSTEP's web chapters are free to read, but the authors ask readers to link to them rather than mirror them. |

After every manual step, open the downloaded content once while still online and copy it to the second backup drive.
