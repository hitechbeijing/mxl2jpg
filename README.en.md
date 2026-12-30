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
  If it still doesn't fit, the layout scale shrinks; below the warn threshold (default 50%,
  configurable in mxl2jpg.conf) the conversion is refused by default (`--force` overrides;
  the 10% scale floor is a hard limit and cannot be configured).
- **Equal-height system reflow**: explicitly paginated scores get uniform system spacing filling
  each page; pages with a title keep top whitespace, pages without start at the content top.
  Disable with `--no-reflow`.
- **Fonts**: music font defaults to the bundled **Bravura** (SMuFL standard); text/lyrics
  default to **Noto Sans CJK SC**, replaceable via `text-font` in `conf/mxl2jpg.conf`.
- **UI languages**: Simplified Chinese / Traditional Chinese / English;
  **switch by editing `language` in `conf/mxl2jpg.conf`**.
- **Runtime configuration**: copy the bundled `conf/mxl2jpg.conf.default` to `conf/mxl2jpg.conf`
  to change language, fonts, default options, layout defaults, etc.; Docker can override
  everything via environment variables.
- **Parallel rendering**: engraving is serial; rasterization/encoding run in parallel
  (`--threads`), automatically throttled by available memory.
- Invalid or missing arguments print an error plus help and exit with code 2 — nothing is converted.

## Performance Benchmark

The numbers below help you pick parameters. Measured on an **AMD Ryzen 9 5950X
(16-core / 32-thread, AVX2) · 64 GB RAM · Windows** machine: a 2-page vocal score
(Dichterliebe, `--format jpg`), each configuration run 3 times and the **median** (ms)
recorded.

> **TL;DR**: For regular A4/A3 output the fixed cost (startup + engraving, ~620 ms)
> dominates — 100–300 dpi is nearly free. Rasterization only becomes the bottleneck with
> large paper (A2/A1) or high dpi (≥600). Multithreading gives little on a 2-page file
> (2 threads already saturate), and SIMD level differs by <6%. For daily use the default
> `300 dpi + auto` is plenty; only bulk A1/A2 output is worth tuning dpi and thread count.

### DPI × paper

![DPI vs. time](docs/benchmark/dpi.png)

| dpi | A4 | A3 | A2 | A1 |
|---|---|---|---|---|
| 100 | 639 | 663 | 722 | 852 |
| 150 | 709 | 672 | 752 | 882 |
| 300 | 708 | 766 | 909 | 1181 |
| 600 | 875 | 1088 | 1488 | 2290 |
| 1200 | 1446 | 2222 | 3826 | 6755 |

At a given dpi, time scales ≈ with paper area (A4 : A3 : A2 : A1 = 1 : 2 : 4 : 8).

### Threads × paper (--dpi 600)

![Threads vs. time](docs/benchmark/threads.png)

| threads | A4 | A3 | A2 | A1 |
|---|---|---|---|---|
| 1 | 1020 | 1408 | 2100 | 3529 |
| 2 | 832 | 1064 | 1478 | 2322 |
| 4 | 852 | 1047 | 1492 | 2310 |
| 8 | 826 | 1040 | 1511 | 2346 |
| 16 | 836 | 1107 | 1499 | 2401 |
| 32 | 845 | 1065 | 1501 | 2303 |
| auto | 853 | 1047 | 1508 | 2340 |

A 2-page job has only 2 pages to parallelize, so **2 threads already saturate**; still,
the larger the paper the bigger the 1→2-thread speedup (A4 saves 19%, A1 saves 34%).

### SIMD level × paper (--dpi 600)

![SIMD vs. time](docs/benchmark/simd.png)

| simd | A4 | A3 | A2 | A1 |
|---|---|---|---|---|
| scalar | 872 | 1124 | 1576 | 2471 |
| AVX2 | 875 | 1074 | 1536 | 2322 |
| AVX-512 | 901 | 1081 | 1529 | 2297 |
| auto | 858 | 1067 | 1498 | 2324 |

> AVX-512 is not supported on the test machine — selecting it falls back to AVX2.
> scalar / AVX2 / auto differ by <6%, negligible for small files; SIMD pays off more in
> batch jobs with more pages and larger sheets.

## Runtime Requirements

| Platform | Minimum version | Notes |
|---|---|---|
| Windows | **Windows 10 x64 1809** (build 17763) | Includes Windows 11 / Windows Server 2019 and later, x64 |
| macOS | **macOS 12 Monterey or later** | 64-bit Macs |
| Linux | **RHEL 8 / 9** | Red Hat Enterprise Linux 8, 9 and compatible distros (Rocky / AlmaLinux …); for other distros use the Docker image |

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
| `--force` | off | Allow scaling below the warn threshold (default 50%, configurable in conf; hard floor 10%); the "font too small" warning is always printed |
| `--page-width/--page-height <n>` | source or A4 | Page size in 0.1 mm (100–12000); fixed once given |
| `--pages <sel>` | all | Selected pages only: `3` / `1-4` / `1,3,5-7` |
| `--format <list>` | jpg,png | `jpg` / `png` / `pdf` / `svg` / `all`, comma-separated |
| `--no-mono` | — | Disable binarization, keep grayscale antialiasing |
| `--threads <n>` | 0 (auto) | Parallel rasterization threads; 0 = CPU cores (adaptive, max 256), 1 = serial; auto-throttled by memory (budget defaults to ~60% of physical RAM) |
| `--simd <mode>` | auto | SIMD pixel-kernel level: `auto`/`scalar`/`avx2`/`avx512`; auto = highest supported by CPU at runtime; an explicit unsupported level warns and falls back (one binary deploys to old and new machines; use `avx512` on capable servers). Also settable via config `simd` or env `MXL2JPG_SIMD`. Large pages (output ≥16MB) automatically use non-temporal stores straight to DRAM (skips cache read-for-ownership; DDR5-server friendly), while small outputs stay in cache for the encoders |
| `--breaks <mode>` | per XML | `auto`/`encoded`/`line`/`none`/`smart`; default: follow explicit marks, otherwise single page |
| `--no-reflow` | off | Keep Verovio's native system spacing (no equal-height reflow) |
| `--page-number <mode>` | none | `none`/`header`/`footer`/`both` (header top-right / footer bottom-center) |

**Output naming**: multi-page scores produce `<name>-p01.jpg/.png`, `<name>-p02.jpg/.png`, …
(zero-padded page numbers); single-page scores produce `<name>.jpg/.png`. PDF is always a single
`<name>.pdf` (multi-page container); SVG is one `<name>-pNN.svg` per page.

## Using the Docker Image

```sh
docker compose run --rm mxl2jpg score.mxl -o /data --format jpg --dpi 300
```

Everything after the service name is passed to mxl2jpg — same options as a local install.

## High-Throughput Deployment (Servers / Kubernetes)

A single process already parallelizes **per page** (threads = cores, memory-budget throttling) —
best for "finish one big score fast". For **aggregate throughput** over many jobs, scale out:
**multiple K8s pods + a message queue** maximizes performance.

```
producer (API/batch) → queue (RabbitMQ/Kafka/Redis Stream/SQS)
                     → N worker pods (this image, one mxl2jpg job per pod at a time)
                     → object storage / shared volume (artifacts)
```

- **One job per pod**: jobs are stateless and outputs are idempotent (same names overwrite),
  so a failed job simply goes back to the queue; scale pod count on **queue depth** with
  KEDA/HPA, down to zero when idle.
- **Always set thread/memory limits explicitly in containers**: the auto mode probes the
  **host's** cores/RAM (`/proc/meminfo` is not cgroup-aware). With pod CPU/memory limits set,
  align them via env vars or you risk core oversubscription and OOMKills:

  ```yaml
  env:
    - { name: MXL2JPG_THREADS_CAP,          value: "4" }    # = pod CPU limit
    - { name: MXL2JPG_RASTER_MEM_BUDGET_MB, value: "3072" } # ≈ 60% of pod memory limit
    - { name: MXL2JPG_SIMD,                 value: "auto" } # explicit avx512 on capable node pools
  ```

- **Memory sizing**: the per-page intermediate bitmap ≈ width px × height px × 4 B
  (A4@600dpi ≈ 139 MB, A0@1200dpi ≈ 8.9 GB). The budget must fit at least one page; leave
  pod-limit headroom for encoding/layout. Give high-dpi/large-format jobs their own node pool.
- **Heterogeneous nodes are safe**: `simd=auto` picks the best tier at runtime via CPUID
  (avx512 > avx2 > scalar); an explicit `avx512` on an incapable node only warns and falls
  back — never crashes. NFD labels + nodeSelector can pin jobs to AVX512 + DDR5 node pools.
- **All configuration via env vars** (`MXL2JPG_*`) — no conf mount needed; the image is
  self-contained with zero host dependencies.

## Building (three platforms)

The same standard actions on all three platforms, uniformly expressed as CMake commands:
**configure → cmake --build → cmake --install**.

`configure` (`configure.bat` on Windows) is backed by one shared `configure.cmake` core and
performs the CMake configure step (creating `build/` and its cache); building, installing and
cleaning afterwards all use native cmake commands, identical on all platforms:

| Standard action | Command | Notes |
|---|---|---|
| Configure | `./configure ...` (Windows: `configure.bat ...`) | Creates the build dir and CMake cache |
| Build | `cmake --build build --parallel` | Incremental build (does not clean) |
| Install | `cmake --install build` | Flat install into `--prefix` |
| Clean | `cmake -E rm -rf build` | Removes the entire build dir (incl. the CMake cache); for a fresh rebuild after switching Qt / toolchain |
| Package | See the per-platform sections | Windows setup.exe / macOS pkg / Linux tar.gz; independent step, does not depend on install |

configure also generates a top-level `Makefile` in the repo root that forwards to cmake:
**when make is available** (nmake / mingw32-make also work), `make` / `make install` /
`make clean` / `make package` are equivalent shortcuts for the table above, with parallelism
set via configure's `--jobs=N` (defaults to all cores). To change configuration, rerun
configure — do not edit the generated Makefile.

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

Fonts ship with the repo (`fonts/`: NotoSansCJKsc-Regular.otf + Bravura.otf/.json) and are
bundled automatically (those 2 fonts by default, no flags needed); users can swap them in conf.
mxl2jpg keeps its own Verovio adaptations for SVG output, MusicXML import and score-layout
requirements as patches in `patches/`. They are **applied automatically and idempotently** at
configure time so they can be maintained across Verovio upgrades.

Common requirements: **CMake ≥ 3.21**, **LLVM/Clang (with a complete C++20 standard library)**,
**Qt 6** (Core / Gui / Concurrent / Xml / Svg), Ninja (recommended).

> macOS / Linux: use **LLVM 17+ clang + libc++** (complete C++20 required, e.g. `<format>`).
> Windows: MSVC (VS2022+).

### Windows

Requirements: Visual Studio 2022+ (MSVC; verified with VS2026), Qt 6 official installer
(msvc build; verified with 6.8 / 6.12), CMake, Ninja. No manual code-page setup is needed on
Chinese systems — the project already compiles with `/utf-8`.

```bat
cd mxl2jpg
configure.bat --with-qt=C:\Qt\6.8.6\msvc2022_64
cmake --build build --parallel
cmake --install build --prefix C:\mxl2jpg
```

With make (nmake / mingw32-make also work) available, `make` / `make install` / `make clean` /
`make package` work as equivalent shortcuts; without make, package by calling
`..\win-app\60-make-setup.bat` directly (set the `APP_BUILD` environment variable to the build
dir first) — it produces a single-file setup.exe installer.

After the build, `build\` is **self-contained and runnable**: Qt runtime DLLs / plugins, the
VC++ runtime, the two Verovio DLLs (`verovio.dll` + `verovio_deps.dll` — trimmed and split to
stay under Windows' 65535-export limit), `data\` resources and `fonts\` are all deployed next to
the exe automatically. Target machines need no dependencies installed.
Compatible with Windows 10 1809 and later.

### macOS

Install Xcode Command Line Tools, CMake and Ninja, plus LLVM/Clang meeting the C++20
requirement above and Qt 6. Use compatible, preferably identical, toolchains for Qt and the
application so their runtime libraries match.

```sh
cd mxl2jpg
./configure --with-qt=/path/to/qt \
            --cc=/path/to/clang --cxx=/path/to/clang++
cmake --build build --parallel
cmake --install build --prefix /usr/local
```

The trimmed Verovio build and project-specific patches are handled by configure. When
distributing the application, deploy Qt frameworks and plugins with `macdeployqt` (or make
sure they are visible on the target machine), and handle compiler runtime libraries such as
libc++ according to your build.

### Linux

Requirements: **LLVM/Clang 17+ (with libc++)**, Qt 6, CMake, Ninja.
Use LLVM/Clang + libc++ throughout; build Qt from source with the same toolchain (ABI consistency).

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

For usage see **"Using the Docker Image"** above (compose file `docker/docker-compose.yaml`).

Useful build args: `--build-arg JOBS=8`,
`--build-arg BASE_IMAGE=<base image>` (any Linux base image). The final image is a clean base image plus a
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
./configure --with-qt=/path/to/qt \
            --cc=$LLVM/bin/clang --cxx=$LLVM/bin/clang++ \
            --cmake-args="-DCMAKE_CXX_FLAGS='-stdlib=libc++' -DCMAKE_EXE_LINKER_FLAGS='-stdlib=libc++ -lc++abi'"
cmake --build build --parallel
cmake --install build                       # flat install into --prefix
# self-contained tar.gz (equivalent to make package, no make needed):
cmake --install build --prefix build/staging/mxl2jpg
cmake -E tar czf build/mxl2jpg-linux.tar.gz -- build/staging/mxl2jpg
```

At runtime Qt 6 and libc++ must be visible (bundled or system-installed). Do not mix with a
libstdc++-built Qt (ABI risk).

### Common configure options

See `./configure --help` / `configure.bat --help` for the full list:

| Option | Description |
|---|---|
| `--with-qt=DIR` | Qt install prefix (contains lib/cmake/Qt6) |
| `--prefix=DIR` | Install prefix for `make install` |
| `--cc=` / `--cxx=` | C / C++ compiler |
| `--ninja=EXE` / `--cmake=EXE` / `--generator=NAME` | Build tools and generator |
| `--verovio=DIR` | Verovio source directory (default ../verovio-version-6.5.0) |
| `--build-dir=DIR` / `--build-type=` / `--jobs=N` | Build dir / Release\|Debug / parallelism for the make shortcuts (baked into the generated Makefile; defaults to all cores) |
| `--cmake-args="..."` | Pass-through native CMake arguments |

`CFLAGS` / `CXXFLAGS` / `LDFLAGS` environment variables are forwarded as well. The arguments of
each configure run are recorded in `build/configure.args.txt` for reproducibility.

## Config file (conf/mxl2jpg.conf)

The install `conf/` directory ships a default config `mxl2jpg.conf.default` (read-only,
defaulting to Simplified Chinese). **To customize: copy it to `mxl2jpg.conf` in the same
directory and edit that**:

| Platform | User config path |
|---|---|
| Windows | `<install dir>\conf\mxl2jpg.conf` |
| macOS | `/usr/local/lib/mxl2jpg/conf/mxl2jpg.conf` |
| Linux | `<install dir>/conf/mxl2jpg.conf` |

```sh
# macOS / Linux
cp conf/mxl2jpg.conf.default conf/mxl2jpg.conf
# Windows
copy conf\mxl2jpg.conf.default conf\mxl2jpg.conf
```

It lets you change **language / fonts / default options / layout defaults / resource limits /
scale warn threshold** — key names and meanings are documented in the file's comments.
Priority: explicit CLI options > environment variables > `mxl2jpg.conf` >
`mxl2jpg.conf.default` > built-in defaults. Upgrades overwrite only `.default`, never the
user config. Docker can override everything via environment variables (each key maps to
`MXL2JPG_<KEY upper-case,'-'>'>`).

## UI languages

Simplified Chinese / Traditional Chinese / English are all built and shipped in one pass —
**switch by editing the `language` line in `conf/mxl2jpg.conf`** (or the `MXL2JPG_LANGUAGE`
environment variable); no rebuild or file swapping needed.

## Local Verovio patches

These patches are mxl2jpg's own Verovio customizations for its rendering and score-presentation
requirements. The changes are maintained as patches in `patches/` rather than scattered through a
source tree, and are applied automatically at configure time:

| Patch | Project-specific requirement and adaptation |
|---|---|
| `0001-svg-empty-glyph-outline.patch` | Suits this project's QtSvg parsing and clean SVG output: outline-less glyphs such as spaces emit neither an empty `<path d=""/>` nor an invalid reference; cursor advancement is unchanged |
| `0002-musicxml-credit-title.patch` | Supports this project's title hierarchy and first-page presentation: append pt to bare credit-words font sizes, use valign when default-y is absent to choose header/footer placement, and set func=first for first-page footers |

The applier `tools/apply-verovio-patches.cmake` is pure CMake, works on all three platforms
without git/patch/python, and is idempotent (skips already-applied patches). Disable with
`-DMXL2JPG_APPLY_VEROVIO_PATCHES=OFF`. Thin per-platform wrappers for manual runs:
`tools\apply-verovio-patches.ps1` (Windows) and `tools/apply-verovio-patches.sh` (macOS/Linux),
both accepting a Verovio directory and a reverse flag; or revert to pristine upstream directly with
`cmake -DVEROVIO_ROOT=<dir> -DREVERSE=ON -P tools/apply-verovio-patches.cmake`.
When upgrading Verovio, a patch conflict is reported explicitly — reapply these project-specific
changes to the new code following the notes in each patch header.

## License

mxl2jpg itself is open source under the **Apache License 2.0** (see `LICENSE`), while the right
to also distribute and serve it under a closed-source / commercial license (whose code may differ
from the open-source version) is reserved.

This distribution includes the following third-party components, whose copyrights remain with their
respective owners; see `THIRD_PARTY_NOTICES.md`:

- **Verovio 6.5.0** (engraving engine, with local patches) — [LGPL-3.0](licenses/verovio/LGPL-3.0.txt);
  full text under `licenses/verovio/` (the LGPL-3.0 additions and the GPL-3.0 text it incorporates),
  with upstream source and local patches in `patches/`.
- **Qt 6** (Core / Gui / Concurrent / Xml / Svg, dynamically linked) — LGPL-3.0 (The Qt Company also
  offers GPL-3.0 / commercial options).
- **Bravura** and **Noto Sans CJK SC** fonts — SIL Open Font License 1.1.

> Note: Verovio and Qt are both LGPL-3.0; dynamic linking imposes no copyleft on mxl2jpg's own code,
> so a closed-source commercial offering is unaffected. The locally patched Verovio itself, however,
> must remain LGPL-3.0 and is published with this repository.