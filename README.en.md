# mxl2jpg

**[中文主页](README.md)**

A pure command-line tool that converts **MusicXML scores** into **black-and-white JPG / PNG**
(plus bitmap PDF and vector SVG). Built with C++20 / Qt 6 / the
[Verovio 6.5.0](https://github.com/rism-digital/verovio) engraving engine.
Runs on **Windows / macOS / Linux**.

## The Problem It Solves

In the AI era, large language models can already generate **MusicXML and MIDI** on demand —
but that is machine-readable data only: **they cannot produce human-readable staff notation**.
mxl2jpg closes that last-mile gap: it gives AI models (and any automation pipeline) a reliable
command-line tool that turns MusicXML into publication-quality, human-readable sheet music
images / PDF with a single command.

Built for musicians of all kinds:

- **Composers** — instantly preview AI-assisted or auto-generated works;
- **Performers** — get clean, rehearsal-ready instrumental parts anytime;
- **Lead vocalists** — obtain vocal scores with lyrics;
- **Music teachers** — batch-produce teaching materials, handouts and exercise sheets.

## Example: One Sentence to an LLM, Print-Ready Sheet Music Back

mxl2jpg's natural partner is an LLM: **the model "writes the music" (generates MusicXML),
mxl2jpg "engraves and renders it" (publication-quality layout at print resolution)**.
You describe what you want in plain language — no notation software (MuseScore / Sibelius …),
no MusicXML knowledge, and no commands to memorize: the model learns the tool on its own by
reading its help output. **All you install is mxl2jpg itself — the model takes care of
everything else.**

A real-world session — a custom finger-technique exercise sheet for a grade-6 piano student:

**You tell the LLM (plain natural language):**

> Make a practice score for a grade-6 piano student, focused on finger technique, covering
> both high and low registers. No more than 5 systems per page, laid out for A4 printing,
> clean, tidy and readable; put all explanatory text below the staff; output as JPG images.
> The tool mxl2jpg can convert MusicXML to images.

**The LLM does three things automatically:**

1. Writes a generator script (e.g. `gen_finger6.mjs`) producing a 48-measure MusicXML:
   4 measures per system, 4 systems per page, 3 pages, explicit page breaks encoded in the
   XML, all exercise notes placed below the staff;
2. Learns the tool on its own: reads mxl2jpg's help output and assembles the parameters it
   needs (here: 300 dpi JPG, honoring the source page breaks, footer page numbers) —
   no user involvement;
3. Delivers the result. The model's reply (excerpt):

> Done. Three A4 pages of exercise sheet music generated and delivered
> (JPG, 300 dpi, 2460×3481 px, ready to print).
>
> **Score structure** (48 measures, 4 per system, 4 systems per page, 3 pages, footer page numbers):
>
> - **Page 1 · Fundamentals**: ① five-finger positions (RH C5–C6 / LH C3–C4, parallel two octaves)
>   ② contrary-motion scales (RH ascending, LH descending toward C2) ③ hand independence with
>   high/low-register call-and-response (held notes against runs) ④ two-octave scales (LH sweeping down to C2)
> - **Page 2 · Arpeggios & chromatics**: ⑤ triad arpeggios I–IV–V–I ⑥ broken seventh chords
>   ⑦ chromatic scales (contrary then parallel, full accidentals and fingerings) ⑧ wide-position broken chords
> - **Page 3 · Advanced technique**: ⑨ repeated-note finger changes (4-3-2-1 rotation)
>   ⑩ trills (3-4 to 4-5) ⑪ octave practice (RH high octave, LH low octave)
>   ⑫ combined sweep (lowest C2 → highest C6, full-range closing chord)
>
> **Layout**: all explanatory text (12 exercise notes, tempo suggestions) below each grand
> staff; fingerings marked at key spots (scale thumb crossings, chromatics, arpeggios,
> finger changes, octaves 1/5); equal-height, evenly spaced systems; title and subtitle
> centered in the first-page header.
>
> **Files**: finished JPGs `D:\Documents\finger6out\finger6-p01~p03.jpg`; score source
> `finger6.musicxml`; generator script `gen_finger6.mjs` (edit, rerun `node gen_finger6.mjs`,
> convert again).
>
> Want changes (a 2-page condensed version, a different key, larger notation, adding/removing
> exercises)? Just say so and I'll regenerate.

**How this helps you:**

- **Zero environment burden**: mxl2jpg itself is the only thing you install. Any other
  runtimes needed along the way (Node.js for the `.mjs` generator script above, Python for
  certain tasks) are installed automatically by the model **with your consent** — you never
  install or configure anything else;
- **Request → finished product**: plain language in, print-ready staff notation out —
  no notation software in between;
- **Engraving quality is guaranteed**: the Bravura music font, equal-height system reflow,
  true 300 dpi A4, page numbers and headers are handled deterministically by mxl2jpg —
  not "drawn" by the model;
- **Zero-cost revisions**: say "make it 2 pages" or "change the key", the model edits the
  script and reruns — new images in seconds;
- **Same workflow** for batch teaching materials, vocal scores, rehearsal parts, and any
  unattended automation pipeline.

## Features

- **Input**: `.mxl` (compressed MusicXML) and `.xml` / `.musicxml` (uncompressed); multiple files
  per invocation. `.mxl` archives are unpacked by the tool itself (root document via
  `META-INF/container.xml`), so source page layout / explicit page breaks / headers are preserved.
  UTF-8 BOM is handled automatically.
- **Output** (`--format`, comma-separated, default `jpg,png`):
  - `jpg` — pure black-and-white grayscale JPEG (lossy)
  - `png` — 1-bit black-and-white PNG (lossless)
  - `pdf` — bitmap B/W PDF (all pages in one file; embedded bitmaps are pixel-identical to the
    JPGs, physical page size = pixels / `--dpi`, i.e. true DPI equals `--dpi`)
  - `svg` — vector SVG (nested `<svg>` flattened; opens directly in browsers and generic
    renderers such as QtSvg)
  - `all` — all four
- **Resolution**: `--dpi` 100–1200, default 300.
- **Pagination**: everything follows the XML by default — explicit page-break marks
  (`<print new-page="yes">`) are respected; without marks the score is forced onto a single page
  (paper grows / scale shrinks to fit). Use `--breaks auto/line/smart` to let Verovio paginate
  automatically; `--pages 1,3-5` converts only selected pages.
- **Adaptive paper size**: when no paper is specified, starts from the source-declared size
  (A4 if absent) and steps up to the smallest standard size that fits (A4–A0, incl. landscape).
  If it still doesn't fit, the layout scale shrinks; below 50% the conversion is refused by
  default (`--force` overrides, hard floor 10%).
- **Equal-height system reflow**: explicitly paginated scores get uniform system spacing filling
  each page; pages with a title keep top whitespace, pages without start at the content top.
  Disable with `--no-reflow`.
- **Fonts**: music font is always the bundled **Bravura** (SMuFL standard); text/lyrics
  default to **Noto Sans CJK SC**, replaceable via `--text-font`.
- **UI languages**: Simplified Chinese / Traditional Chinese / English. All UI strings live in a
  separate language library — **switch languages by replacing one file**, no rebuild needed
  (see below).
- **Parallel rendering**: engraving is serial; rasterization/encoding run in parallel
  (`--threads`), automatically throttled by available memory.
- Invalid or missing arguments print an error plus help and exit with code 2 — nothing is converted.

## Runtime Requirements

| Platform | Minimum version | Notes |
|---|---|---|
| Windows | **Windows 10 x64 1809** (build 17763) | Includes Windows 11 / Windows Server 2019 and later, x64 |
| macOS | **macOS 12 Monterey** | Apple Silicon (arm64) and Intel (x86_64) |
| Linux | **RHEL 8 / 9** | Red Hat Enterprise Linux 8, 9 and compatible distros (Rocky / AlmaLinux / Kylin …); for other distros use the Docker image |

- **No desktop environment needed**: rendering uses Qt offscreen — runs on servers, over
  SSH, and inside containers;
- **Zero dependencies to install**: Qt runtime, the music font (Bravura) and the CJK text
  font (Noto Sans CJK SC) are all bundled — unpack and run, nothing else to install;
- Older systems or other Linux distros: use the Docker image to sidestep host library
  versions (see below).

## Usage

```sh
mxl2jpg score.mxl -o /out                    # 300dpi, writes score.jpg + score.png
mxl2jpg score.mxl -o /out --dpi 600          # 600dpi
mxl2jpg a.mxl b.musicxml -o /out             # multiple files
mxl2jpg score.mxl -o /out --pages 2          # page 2 only
mxl2jpg score.mxl -o /out --pages 1,3-5      # pages 1, 3, 4, 5
mxl2jpg score.mxl -o /out --format pdf       # bitmap PDF only
mxl2jpg score.mxl -o /out --format jpg,pdf   # JPEG + PDF
mxl2jpg score.mxl -o /out --format svg       # vector SVG only
mxl2jpg score.mxl -o /out --format all       # jpg + png + pdf + svg
mxl2jpg score.mxl -o /out --no-mono          # keep grayscale antialiasing (no binarization)
mxl2jpg score.mxl -o /out --threshold 100    # adjust binarization threshold
```

(`mxl2jpg.exe` on Windows; `./mxl2jpg` on macOS / Linux.)

| Option | Default | Description |
|--------|---------|-------------|
| `--dpi <n>` | 300 | Output resolution, 100–1200 |
| `-o, --output <dir>` | **required** | Output directory |
| `--quality <n>` | 95 | JPEG quality (0–100) |
| `--threshold <n>` | 128 | Binarization threshold (0–255, lower = "blacker") |
| `--paper <size>` | auto | `auto`/`a4`/`a3`/`a2`/`a1`/`a0`; auto = smallest standard size that fits (incl. landscape, up to A0); explicit size is fixed portrait, scale shrinks if needed |
| `--force` | off | Allow scaling below 50% (hard floor 10%); the "font too small" warning is always printed |
| `--page-width/--page-height <n>` | source or A4 | Page size in 0.1 mm (100–12000); fixed once given |
| `--text-font <file>` | auto | Text/lyrics font (default NotoSansCJKsc; legacy name `--cjk-font` still works) |
| `--pages <sel>` | all | Selected pages only: `3` / `1-4` / `1,3,5-7` |
| `--format <list>` | jpg,png | `jpg` / `png` / `pdf` / `svg` / `all`, comma-separated |
| `--no-mono` | — | Disable binarization, keep grayscale antialiasing |
| `--threads <n>` | 0 (auto) | Parallel rasterization threads; 0 = CPU cores (capped at 8), 1 = serial; auto-throttled by memory |
| `--breaks <mode>` | per XML | `auto`/`encoded`/`line`/`none`/`smart`; default: follow explicit marks, otherwise single page |
| `--no-reflow` | off | Keep Verovio's native system spacing (no equal-height reflow) |
| `--page-number <mode>` | none | `none`/`header`/`footer`/`both` (header top-right / footer bottom-center) |

**Output naming**: multi-page scores produce `<name>-p01.jpg/.png`, `<name>-p02.jpg/.png`, …
(zero-padded page numbers); single-page scores produce `<name>.jpg/.png`. PDF is always a single
`<name>.pdf` (multi-page container); SVG is one `<name>-pNN.svg` per page.

## Using the Docker Image: Call the Container from the Host

The image is "a ready-made mxl2jpg command": the ENTRYPOINT is mxl2jpg itself (headless
offscreen rendering is set up automatically — no X server / display needed), and the working
directory inside the container is `/data`. **You never need to enter the container** — mount
the host directory holding your scores, fire one `docker run`, and the images land directly
in that host directory.

For building the image see "Building → Linux → Docker" below; with an existing image
(or one imported via `docker load`), just use it:

### One-shot conversion (recommended)

Linux / macOS (with `score.mxl` in the current directory):

```sh
docker run --rm -v "$PWD":/data mxl2jpg:1.0.0 score.mxl -o /data --format jpg --dpi 300
# container is removed when done; score.jpg (or score-p01.jpg…) appears in the current dir
```

Windows PowerShell:

```powershell
docker run --rm -v "${PWD}:/data" mxl2jpg:1.0.0 score.mxl -o /data --format jpg --dpi 300
```

Windows cmd:

```bat
docker run --rm -v "%cd%:/data" mxl2jpg:1.0.0 score.mxl -o /data --format jpg --dpi 300
```

Key points:

- `-v <host dir>:/data` mounts the host directory as `/data` (the image's default working
  directory), so inputs can be plain relative file names and `-o /data` writes back to the
  same host directory;
- **All mxl2jpg options go after the image name, exactly as on a local install**:
  `--format jpg,pdf`, `--pages 1,3-5`, `--breaks encoded`, `--page-number footer`, `--dpi 600`, …;
- `--rm` removes the container afterwards — nothing left behind; the image is reusable.

### Separate input / output directories (absolute-path mounts)

```sh
docker run --rm \
  -v /home/me/scores:/in:ro \
  -v /home/me/out:/out \
  mxl2jpg:1.0.0 /in/a.mxl /in/b.musicxml -o /out --format all
```

On Windows, write host paths in local form: `-v D:\scores:/in:ro -v D:\out:/out`.
`:ro` on the input mount protects your source files.

### Long-lived container + docker exec (batch / frequent calls)

Starting a container per file costs a second or two; for batch work keep one running and
exec into it repeatedly:

```sh
# start a long-lived container (override the ENTRYPOINT so it stays alive)
docker run -d --name mxl2jpg --entrypoint /bin/sh \
  -v /home/me/scores:/data mxl2jpg:1.0.0 -c "sleep infinity"

# call repeatedly, identical to a local command line
docker exec mxl2jpg mxl2jpg a.mxl -o /data --format jpg
docker exec mxl2jpg mxl2jpg b.mxl -o /data --format pdf --dpi 600

docker rm -f mxl2jpg   # remove when done
```

### Switching UI language / file ownership

- All three language libraries ship inside the image
  (`/opt/mxl2jpg/lang/{zh_CN,zh_TW,en_US}/`). In a long-lived container, switch languages by
  copying a built-in library over the active one:

  ```sh
  docker exec mxl2jpg cp /opt/mxl2jpg/lang/en_US/libmxl2jpg_lang.so /opt/mxl2jpg/libmxl2jpg_lang.so
  ```

  For one-shot runs, mount a language library from the host instead:
  `-v /path/to/libmxl2jpg_lang.so:/opt/mxl2jpg/libmxl2jpg_lang.so:ro`.
- On Linux hosts, output files are owned by root by default; add
  `--user "$(id -u):$(id -g)"` to make them belong to the current user.

## Building (three platforms)

Unified flow: **configure → make → make install**
(on Windows: `configure.bat` + `cmake --build/--install`).

### Preparation: source layout

This project depends on the [Verovio](https://github.com/rism-digital/verovio) engraving engine
and uses its **version-6.5.0** release. The Verovio source is **not part of this repository**;
by default it is expected at `../verovio-version-6.5.0/` next to this repo (override with
`--verovio=DIR`). Download that release's source, extract it, and place it side by side:

```
workdir/
├─ mxl2jpg/                  ← this repo
└─ verovio-version-6.5.0/    ← Verovio source
```

Fonts ship with the repo (`fonts/`: Bravura.otf/.json + NotoSansCJKsc-Regular.otf); pass
`--bravura-dir=fonts --cjk-font=fonts/NotoSansCJKsc-Regular.otf` when configuring.
Local Verovio bug fixes live as patches in `patches/` and are **applied automatically and
idempotently** at configure time — the upstream source tree stays untouched.

Common requirements: **CMake ≥ 3.21**, **LLVM/Clang (with a complete C++20 standard library)**,
**Qt 6** (Core / Gui / Concurrent / Xml / Svg), Ninja (recommended).

> **macOS / Linux must be built with LLVM/Clang**: the system compilers do not support complete
> C++20 (Apple Clang lacks `<format>` and other library features; distro GCC's libstdc++ may be
> too old as well). This project uses `<format>` and other C++20 features — use
> **LLVM 17+ clang + libc++**. Windows is the exception: MSVC (VS2022+) ships complete C++20.

### Windows

Requirements: Visual Studio 2022+ (MSVC; verified with VS2026), Qt 6 official installer
(msvc build; verified with 6.8 / 6.12), CMake, Ninja. No manual code-page setup is needed on
Chinese systems — the project already compiles with `/utf-8`.

```bat
cd mxl2jpg
configure.bat --with-qt=C:\Qt\6.8.6\msvc2022_64 --bravura-dir=fonts --cjk-font=fonts\NotoSansCJKsc-Regular.otf --lang=zh_CN
cmake --build build --parallel
cmake --install build --prefix C:\mxl2jpg
```

After the build, `build\` is **self-contained and runnable**: Qt runtime DLLs / plugins, the
VC++ runtime, the two Verovio DLLs (`verovio.dll` + `verovio_deps.dll` — trimmed and split to
stay under Windows' 65535-export limit), `data\` resources and `fonts\` are all deployed next to
the exe automatically. Target machines need no dependencies installed.
Compatible with Windows 10 1809 and later.

### macOS

Requirements: **LLVM/Clang 17+ (with libc++)**, Qt 6, CMake, Ninja, and the Xcode SDK
(provided by Command Line Tools). The stock Apple Clang **does not support complete C++20
(missing `<format>` etc.)** and cannot be used. Build Qt from source with the same LLVM
toolchain so the whole chain shares one libc++ ABI.

```sh
# 1. Get LLVM (Homebrew or an official release prebuilt package)
brew install llvm ninja cmake        # or extract LLVM-*-macOS-ARM64.tar.xz anywhere
LLVM=/opt/homebrew/opt/llvm          # for the official package, point at the extracted dir

# 2. configure: compiler and libc++ given explicitly
cd mxl2jpg
./configure --with-qt=/path/to/qt --bravura-dir=fonts \
            --cjk-font=fonts/NotoSansCJKsc-Regular.otf \
            --cc=$LLVM/bin/clang --cxx=$LLVM/bin/clang++ \
            --cmake-args="-DCMAKE_EXE_LINKER_FLAGS='-L$LLVM/lib -lc++ -lc++abi'" \
            --lang=zh_CN --osx-arch=arm64 --osx-min=12.0
make -j8
make install        # flat install into --prefix (default /usr/local)
```

- `--osx-arch=arm64|x86_64`, `--osx-min=` deployment target, `--sdk=` explicit SDK.
- Qt plugins (offscreen / cocoa / qjpeg) are deployed next to the executable at build time;
  deploy the Qt frameworks themselves with `macdeployqt` (or make sure Qt libraries are
  visible on the target machine).
- If the target machine's system libc++ is too old, bundle LLVM's `libc++.1.dylib` /
  `libc++abi.1.dylib` next to the executable (or in `lib/`).

### Linux

Requirements: **LLVM/Clang 17+ (with libc++)**, Qt 6, CMake, Ninja.
Distro GCC/libstdc++ often lacks `<format>` and other C++20 library features — **use
LLVM/Clang + libc++ throughout**, and build Qt from source with the same toolchain so the
whole chain shares one ABI.

**Option 1: Docker (recommended, fully automated toolchain).** Two Dockerfiles are provided:

| File | Toolchain | Use case |
|---|---|---|
| `docker/Dockerfile.multi` | LLVM 23 (clang + libc++) and Qt 6.8.6 built from source, multi-stage split images | Full libc++ chain, independent of the system libstdc++ version (recommended) |
| `docker/Dockerfile` | System Clang 17 + libstdc++, Qt built from source | Faster build; requires a recent system libstdc++ (GCC 13+ runtime) |

LLVM / Qt / Verovio sources are **downloaded at build time**
(`--build-arg LLVM_URL/QT_URL/VEROVIO_URL` can point to intranet mirrors; for offline builds,
uncomment the COPY lines inside the Dockerfiles to use local packages instead).
The build context is the **parent directory of this repo** (paths inside the Dockerfiles start
with `mxl2jpg/`):

```sh
cd ..    # parent of mxl2jpg
docker build -f mxl2jpg/docker/Dockerfile.multi -t mxl2jpg:1.0.0 .
# or the system-toolchain variant:
# docker build -f mxl2jpg/docker/Dockerfile -t mxl2jpg:1.0.0 .

docker run --rm -v "$PWD":/data mxl2jpg:1.0.0 /data/score.mxl -o /data
```

For more host-side usage patterns (Windows mount syntax, separate input/output dirs,
long-lived containers with batch exec, language switching, file ownership), see
**"Using the Docker Image: Call the Container from the Host"** above.

Useful build args: `--build-arg MXL2JPG_LANG=zh_CN|zh_TW|en_US`, `--build-arg JOBS=8`,
`--build-arg BASE_IMAGE=<other base image>` (any RPM-based image works). The final image is a clean base image plus a
self-contained `/opt/mxl2jpg` (Qt runtime / plugins / libc++ / fonts all bundled) — no build
tools inside.

`Dockerfile.multi` also supports building the toolchain stages as separate reusable images
(the full LLVM build takes ~1 hour, done only once):

```sh
docker build --target clang-builder -t mxl2jpg-clang:23.1.1 -f mxl2jpg/docker/Dockerfile.multi .
docker build --target qt-builder --build-arg CLANG_IMAGE=mxl2jpg-clang:23.1.1 \
    -t mxl2jpg-qt:6.8.6 -f mxl2jpg/docker/Dockerfile.multi .
docker build --build-arg CLANG_IMAGE=mxl2jpg-clang:23.1.1 --build-arg QT_IMAGE=mxl2jpg-qt:6.8.6 \
    -t mxl2jpg:1.0.0 -f mxl2jpg/docker/Dockerfile.multi .
```

**Option 2: native build** (LLVM/Clang + libc++):

```sh
# 1. Get LLVM: distro packages (e.g. apt install clang-17 libc++-17-dev libc++abi-17-dev),
#    an official release prebuilt package, or build from source (same as the clang-builder
#    stage of Dockerfile.multi)
LLVM=/usr/lib/llvm-17                # adjust to the actual install path

# 2. configure: clang + libc++ given explicitly
cd mxl2jpg
./configure --with-qt=/path/to/qt --bravura-dir=fonts \
            --cjk-font=fonts/NotoSansCJKsc-Regular.otf \
            --cc=$LLVM/bin/clang --cxx=$LLVM/bin/clang++ \
            --cmake-args="-DCMAKE_CXX_FLAGS='-stdlib=libc++' -DCMAKE_EXE_LINKER_FLAGS='-stdlib=libc++ -lc++abi'" \
            --lang=zh_CN
make -j8
make install        # flat install into --prefix
make package        # self-contained tar.gz (staging install + archive)
```

At runtime the Qt 6 libraries and libc++ must be visible (bundled next to the executable or
installed system-wide). If Qt was built against libstdc++ (e.g. distro packages), mixing the
two C++ standard libraries is an ABI risk — build Qt from source with the same LLVM toolchain.

### Common configure options

See `./configure --help` / `configure.bat --help` for the full list:

| Option | Description |
|---|---|
| `--with-qt=DIR` | Qt install prefix (contains lib/cmake/Qt6) |
| `--prefix=DIR` | Install prefix for `make install` |
| `--cc=` / `--cxx=` | C / C++ compiler |
| `--ninja=EXE` / `--cmake=EXE` / `--generator=NAME` | Build tools and generator |
| `--lang=zh_CN\|zh_TW\|en_US` | Bundled UI language (only one is built, default zh_CN) |
| `--verovio=DIR` | Verovio source directory (default ../verovio-version-6.5.0) |
| `--bravura-dir=DIR` / `--cjk-font=FILE` | Bundled font sources |
| `--sdk=` / `--osx-arch=` / `--osx-min=` | macOS SDK / architecture / deployment target |
| `--build-dir=DIR` / `--build-type=` / `--jobs=N` | Build dir / Release\|Debug / default parallelism |
| `--cmake-args="..."` | Pass-through native CMake arguments |

`CFLAGS` / `CXXFLAGS` / `LDFLAGS` environment variables are forwarded as well. The arguments of
each configure run are recorded in `build/configure.args.txt` for reproducibility.

## UI languages (runtime swap, no rebuild)

All help / error / warning / log strings live in a **language library** loaded from next to the
executable at startup:

| Platform | File name |
|---|---|
| Windows | `mxl2jpg_lang.dll` |
| macOS | `libmxl2jpg_lang.dylib` |
| Linux | `libmxl2jpg_lang.so` |

Supported: `zh_CN` (Simplified Chinese), `zh_TW` (Traditional Chinese), `en_US` (English).
**Switching languages = replacing this one file** with a build of another language. If the
library is missing or corrupted, the program falls back to the built-in Simplified Chinese
table — it never crashes. Docker images ship all three language libraries
(`/opt/mxl2jpg/lang/<id>/`).

Build another language separately (standalone project, no Qt / Verovio needed — just CMake and
a C++ compiler):

```sh
cmake -S src/lang -B build-lang-en_US -DMXL2JPG_LANG=en_US
cmake --build build-lang-en_US --config Release
# copy the produced library over the same-named file in the install directory
```

String keys are listed in `src/lang/keys.h`; the three language files
`src/lang/{zh_CN,zh_TW,en_US}.h` map them one by one. After adding/removing strings, run
`node tools/gen-lang-tables.mjs` to regenerate `lang.def` and the built-in fallback table.

## Local Verovio patches

Verovio bug fixes are kept as patches in `patches/` (the upstream source tree is never edited
directly) and applied automatically at configure time:

| Patch | Fix |
|---|---|
| `0001-svg-empty-glyph-outline.patch` | Outline-less glyphs (spaces etc.) no longer emit `<path d=""/>` (QtSvg "Invalid path data") |
| `0002-musicxml-credit-title.patch` | credit-words font size gets a pt suffix; missing default-y resolved via valign (lost titles); first-page footer func=first |

The applier `tools/apply-verovio-patches.cmake` is pure CMake, works on all three platforms
without git/patch/python, and is idempotent (skips already-applied patches). Disable with
`-DMXL2JPG_APPLY_VEROVIO_PATCHES=OFF`. Thin per-platform wrappers for manual runs:
`tools\apply-verovio-patches.ps1` (Windows) and `tools/apply-verovio-patches.sh` (macOS/Linux),
both accepting a Verovio directory and a reverse flag; or revert to pristine upstream directly with
`cmake -DVEROVIO_ROOT=<dir> -DREVERSE=ON -P tools/apply-verovio-patches.cmake`.
When upgrading Verovio, a patch conflict is reported explicitly — re-apply the fix to the new
code following the notes in each patch header.