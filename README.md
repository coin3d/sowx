# SoWx

**SoWx** is a [Coin3D](https://github.com/coin3d/coin) GUI binding for [wxWidgets](https://www.wxwidgets.org/).
It provides the classic Open Inventor "So*Xt*"-style API (render areas, examiner/plane/fly/walk viewers,
input devices, editors, slider sets, print dialog, clipboard) on top of wxWidgets, so Coin (or SGI Open Inventor) scenes can be embedded
in any wxWidgets application.

[![Continuous Integration Build](https://github.com/coin3d/sowx/actions/workflows/continuous-integration-workflow.yml/badge.svg)](https://github.com/coin3d/sowx/actions/workflows/continuous-integration-workflow.yml)
[![Code Scanning - Action](https://github.com/coin3d/sowx/actions/workflows/codeql.yml/badge.svg)](https://github.com/coin3d/sowx/actions/workflows/codeql.yml)

## Contents

- [Supported platforms](#supported-platforms)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [CMake options](#cmake-options)
- [Using SoWx in your project](#using-sowx-in-your-project)
- [Examples and tests](#examples-and-tests)
- [Packaging with CPack](#packaging-with-cpack)
- [Known limitations](#known-limitations)
- [Contributing and support](#contributing-and-support)
- [License](#license)

## Supported platforms

Thanks to wxWidgets' portability, SoWx compiles and runs on:

| Platform | Toolchain / wxWidgets port |
|----------|----------------------------|
| Linux    | GTK (preferred), X11, Qt   |
| Windows 11 | Visual Studio 2022, MSYS2 |
| macOS    | work in progress           |

## Requirements

| Dependency | Version | Notes |
|------------|---------|-------|
| CMake      | ≥ 3.10  | The Autotools build system is **not** maintained. |
| wxWidgets  | ≥ 3.1   | Components used: `gl`, `core`, `base`, `propgrid`. Tested with 3.2 and 3.3. |
| Coin       | ≥ 4.0   | Or SGI Open Inventor, see [below](#using-sgi-open-inventor-instead-of-coin). |
| OpenGL     | –       | |
| Boost      | ≥ 1.48  | Only for the unit tests; headers only (header-only Boost.Test). |

On Linux, CMake locates wxWidgets through `wx-config`, so make sure `wx-config` is on your `PATH`.

If you build Coin from source on Linux, configure it with `-DUSE_EXTERNAL_EXPAT=ON` (it needs the expat
development files: `libexpat1-dev` or `expat-devel`). By default Coin builds its own copy of expat and exports
its `XML_*` symbols, which can get mixed with those of the system `libexpat` used by Mesa: programs may then
crash when the first OpenGL canvas is created.

On Ubuntu (24.04 or later; `libwxgtk3.2-dev` is not available on 22.04) all the dependencies,
Coin included, can be installed with:

```sh
sudo apt-get install build-essential cmake git pkg-config \
     libcoin-dev libwxgtk3.2-dev libglu1-mesa-dev libboost-dev xvfb
```

`xvfb` is only needed to run the tests on a machine without a display.

## Quick start

The repository uses git submodules (`src/Inventor/Wx/common`, `data`, `cpack.d`), so clone recursively:

```sh
git clone --recursive https://github.com/coin3d/sowx.git
cd sowx
# already cloned without --recursive?
git submodule update --init --recursive
```

Configure, build and install:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/opt/SoWx \
      -DCMAKE_PREFIX_PATH="/path/to/Coin3D;/path/to/wxWidgets"
cmake --build build --parallel "$(nproc)"
cmake --install build        # may require sudo for system prefixes
```

- `CMAKE_INSTALL_PREFIX` defaults to `/usr/local`.
- Always give `--parallel` a job count: without one the Makefile generator starts an unbounded
  `make -j`, which can run out of memory.
- `CMAKE_PREFIX_PATH` is only needed when Coin or wxWidgets are not installed in a default location.

### Windows

With Visual Studio 2022, point CMake at your Coin and wxWidgets installations:

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DwxWidgets_ROOT_DIR=C:\path\to\wxWidgets ^
      -DCMAKE_PREFIX_PATH=C:\path\to\Coin3D ^
      -DCMAKE_INSTALL_PREFIX=C:\SoWx
cmake --build build --config Release --target INSTALL
```

The [CI workflow](.github/workflows/continuous-integration-workflow.yml) shows a complete, working
Windows setup using prebuilt wxWidgets and Coin binaries. See also [INSTALL](./INSTALL).

### Using SGI Open Inventor instead of Coin

SoWx also supports SGI Open Inventor, which is packaged on Ubuntu:

```sh
sudo apt-get install inventor-clients inventor-data inventor-demo inventor-dev
cmake -S . -B build -DSOWX_USE_OIV=ON
```

## CMake options

| Option | Default | Description |
|--------|---------|-------------|
| `SOWX_BUILD_SHARED_LIBS` | `ON` | Build a shared library (set `OFF` for static). |
| `SOWX_USE_OIV` | `OFF` | Build against SGI Open Inventor instead of Coin. |
| `SOWX_BUILD_TESTS` | `OFF` | Build the small example/test programs in `test-code/`. |
| `SOWX_BUILD_UNIT_TESTS` | `OFF` | Build the Boost.Test unit tests in `testsuite/` (run with `ctest`). |
| `SOWX_BUILD_DOCUMENTATION` | `OFF` | Build API documentation (requires Doxygen). |
| `SOWX_BUILD_AWESOME_DOCUMENTATION` | `OFF` | Build API documentation in a modern style (requires Doxygen). |
| `SOWX_USE_CPACK` | `OFF` | Enable package generation (requires the `cpack.d` submodule). |
| `SOWX_SANITIZE_ADDRESS` | `OFF` | Compile with AddressSanitizer. |
| `SOWX_BUILD_EGL` | `AUTO` | EGL OpenGL canvas, needed to run natively on Wayland: `AUTO` uses it when wxWidgets is built with it (`wxUSE_GLCANVAS_EGL` in 3.2, `wxHAS_EGL` in 3.3), `ON` requires it, `OFF` ignores it. Coin should be built with EGL too (`COIN_BUILD_EGL`). |
| `HAVE_SPACENAV_SUPPORT` | `ON` | Enable 3Dconnexion Space Navigator support. |
| `SOWX_VERBOSE` | `OFF` | Verbose build output. |

Run `cmake -LH build` to see every available option.

## Using SoWx in your project

After installation, SoWx provides a CMake package config that exports the `SoWx::SoWx` target:

```cmake
find_package(SoWx REQUIRED)
target_link_libraries(my_app SoWx::SoWx)
```

On Unix and MinGW a `pkg-config` file (`SoWx.pc`) is installed as well:

```sh
c++ my_app.cpp $(pkg-config --cflags --libs SoWx) -o my_app
```

A minimal program displaying a red cone with a trackball manipulator:

```cpp
#include <Inventor/Wx/SoWx.h>
#include <Inventor/Wx/SoWxRenderArea.h>
#include <Inventor/manips/SoTrackballManip.h>
#include <Inventor/nodes/SoCone.h>
#include <Inventor/nodes/SoDirectionalLight.h>
#include <Inventor/nodes/SoMaterial.h>
#include <Inventor/nodes/SoPerspectiveCamera.h>
#include <Inventor/nodes/SoSeparator.h>

int main(int, char** argv)
{
    wxWindow* window = SoWx::init(argv[0]);
    if (!window) return 1;

    SoSeparator* root = new SoSeparator;
    root->ref();

    SoPerspectiveCamera* camera = new SoPerspectiveCamera;
    root->addChild(camera);
    root->addChild(new SoDirectionalLight);
    root->addChild(new SoTrackballManip);

    SoMaterial* material = new SoMaterial;
    material->diffuseColor.setValue(1.0f, 0.0f, 0.0f);
    root->addChild(material);
    root->addChild(new SoCone);

    SoWxRenderArea* renderArea = new SoWxRenderArea(window);
    camera->viewAll(root, renderArea->getViewportRegion());
    renderArea->setSceneGraph(root);
    renderArea->setTitle("Trackball");
    renderArea->show();

    SoWx::show(window);
    SoWx::mainLoop();

    delete renderArea;
    root->unref();
    return 0;
}
```

This is adapted from [test-code/Mentor/02.3.Trackball.cpp](test-code/Mentor/02.3.Trackball.cpp).

## Examples and tests

Example programs live in [test-code/](test-code/) and are built with `-DSOWX_BUILD_TESTS=ON`:

| Directory | Contents |
|-----------|----------|
| `Mentor/` | Examples ported from *The Inventor Mentor* |
| `Toolmaker/` | Examples from *The Inventor Toolmaker* (SceneTumble) |
| `viewers/` | Examiner, plane, walk, full and embedded viewers, thumbwheel trims |
| `components/` | Render area, editors (color, material, material list, graph editor; own window and embedded), slider sets, print dialog, clipboard, decorations, multi-view layouts |
| `docexamples/` | The self-contained examples of the API documentation |
| `widgets/` | Thumbwheel, GL area |
| `base/`, `assertdbg/`, `samples/` | Error dialog, crash/assert handling, `glshot` and `teardown-asan` checks, spaceball samples |
| `wxWidgets/` | Plain wxWidgets experiments (sizers, property grid, tree control, EGL) |
| `data/` | Scenes read by the examples (run them from this directory) and `xvfb_runner.sh` |

Tests live in [testsuite/](testsuite/): Boost.Test unit tests (`test_sowx`, `test_sowx_devices`,
`test_sowx_widgets`, `test_sowx_viewers`) and interactive viewer checks (`test_sowx_interactive`,
run for the examiner, plane and stand-alone examiner viewers), which drive the viewers with
synthetic mouse and keyboard events and check the camera. `test_sowx_nodisplay` checks that
`SoWx::init()` fails cleanly without a display (wxGTK only). `test-code/widgets/glarea` and
`test-code/docexamples/clipboard` are run as tests too.

```sh
cmake -S . -B build -DSOWX_BUILD_TESTS=ON -DSOWX_BUILD_UNIT_TESTS=ON
cmake --build build --parallel "$(nproc)"
ctest --test-dir build --output-on-failure
```

The tests open wxWidgets windows and need OpenGL, so on Linux they need a display (X11, or
Wayland with an EGL build of wxWidgets); on a headless machine run them under
`xvfb-run -a ctest ...`, or use the [Docker image](#docker).

> On Windows, building the tests currently requires a static library (`-DSOWX_BUILD_SHARED_LIBS=OFF`).

[testsuite/installed-package-smoke/](testsuite/installed-package-smoke/) is a stand-alone project
that checks an installed SoWx can be used with `find_package(SoWx)`.

### Docker

The [Dockerfile](./Dockerfile) tests SoWx in a clean Ubuntu 26.04 image, locally (the CI does
not use it). It builds the latest wxWidgets (3.3.4) and Coin (4.0.10) from source with EGL,
then builds, installs and checks SoWx with the same script as the Linux CI job
([.github/scripts/build-and-test.sh](.github/scripts/build-and-test.sh)). Running the container
runs the unit and interactive tests and nine examples (examiner viewer, material editor in its
own window and embedded, color editor, plane viewer, walk viewer, tripleview, slider sets, print
dialog) twice: natively on Wayland, on a headless Weston compositor,
and on X11, on Xvfb, both with Mesa software rendering. No display or GPU of the host is used.

Requirements: Docker (on Ubuntu `sudo apt install docker.io docker-buildx`, then add yourself
to the `docker` group: `sudo usermod -aG docker $USER` and log in again) and the submodules.

```sh
git submodule update --init --recursive
docker build -t sowx .                                  # about 20 minutes the first time
docker run --rm -v "$PWD/docker-out:/out" sowx          # Wayland and X11
```

The first build compiles wxWidgets and Coin; Docker caches those steps, so after a change to
SoWx only SoWx is rebuilt. The container takes one argument:

| Command | What it does |
|---------|--------------|
| `docker run --rm -v "$PWD/docker-out:/out" sowx` | tests and examples on Wayland, then on X11 (`all`) |
| `docker run --rm -v "$PWD/docker-out:/out" sowx wayland` | Wayland (Weston) only |
| `docker run --rm -v "$PWD/docker-out:/out" sowx x11` | X11 (Xvfb) only |
| `docker run --rm -it sowx bash` | a shell in the image, to run anything by hand |

The output ends with `== Result: OK` or `== Result: FAILED`, and the exit code is not zero if a
test fails or an example stops early. `docker-out/wayland/` and `docker-out/x11/` receive the
ctest log and one log per example; `docker-out/wayland/` also gets a screenshot per example
(`examinerviewer.png`, `materialeditor.png`, ...), taken by Weston. The files belong to root:
remove them with `sudo rm -rf docker-out` or from a container. Other versions can be tested
with build arguments:

```sh
docker build -t sowx --build-arg WX_VERSION=3.2.9 --build-arg COIN_VERSION=4.0.9 .
```

The image is Ubuntu 26.04 by default; `UBUNTU_VERSION` selects another release, to build and test
on Ubuntu 24.04 too (all the targets):

```sh
docker build -t sowx:24.04 --build-arg UBUNTU_VERSION=24.04 .
docker build -t sowx-oiv:24.04 --build-arg UBUNTU_VERSION=24.04 --target oiv .
```

The `oiv` target builds SoWx against SGI Open Inventor and the wxWidgets packages of Ubuntu
(GLX only, so the tests run on X11 only), as the SGI Open Inventor CI job:

```sh
docker build -t sowx-oiv --target oiv .
docker run --rm -v "$PWD/docker-out:/out" sowx-oiv
```

The `python` target builds SoWx with its Python binding `pivy.gui.sowx`
([python/README.md](python/README.md)) on the Coin, wxWidgets, pivy and wxPython packages of
Ubuntu, nothing compiled but SoWx: pivy and wxPython must use the same Coin and wxWidgets
libraries as SoWx, which the default image (its own wxWidgets 3.3 and Coin) cannot offer, and
pip has no Linux binaries of them. The tests run on X11 (with the `python_*` ones), then the
wheel built in the image, installed in a virtual environment, is smoke tested
(`docker-out/x11/wheel_smoke.log`):

```sh
docker build -t sowx-python --target python .
docker run --rm -v "$PWD/docker-out:/out" sowx-python
```

The images above use Ubuntu 26.04 unless `UBUNTU_VERSION` says otherwise; the "Ubuntu · Python
binding" CI job runs on Ubuntu 24.04, whose packages differ. [docker/Dockerfile.python-ci](docker/Dockerfile.python-ci) reproduces
that job: Ubuntu 24.04, the same packages, and the same build, `python_*` tests (under Xvfb),
wheel and smoke test steps, all at build time, so the image builds only where the job passes.
The wheel is built in a virtual environment with scikit-build-core from pip: the Ubuntu 24.04
package (0.7) is older than `python/pyproject.toml` requires.
Running the container then runs the tests and examples on X11, as the `python` target:

```sh
docker build -t sowx-python-ci -f docker/Dockerfile.python-ci .
docker run --rm -v "$PWD/docker-out:/out" sowx-python-ci
```

#### Wayland

On Wayland SoWx runs through XWayland unless wxWidgets is built with its EGL OpenGL canvas
(`wxUSE_GLCANVAS_EGL` in 3.2, `wxHAS_EGL` in 3.3): the wxWidgets packages of Ubuntu use GLX
only, and then GTK is limited to its X11 backend (`GDK_BACKEND=wayland` makes the
initialization fail). With an EGL build of wxWidgets, and Coin built with EGL
(`COIN_BUILD_EGL`), SoWx enables EGL by itself (`SOWX_BUILD_EGL=AUTO`) and runs natively on
Wayland, as in the Docker image.

### Running the CI locally

The CI jobs call the scripts in [.github/scripts/](.github/scripts/), which configure, build,
install and test SoWx and then build the smoke project. You can run them locally to reproduce a
CI failure. Locally the scripts also run the unit tests; the CI only builds them
(`SOWX_CI_RUN_TESTS=OFF`):

```sh
# <coin|oiv> <shared libs ON|OFF>; SOWX_CI_PREFIX_PATH points at Coin if it is not installed system-wide
SOWX_CI_PREFIX_PATH=/path/to/Coin3D .github/scripts/build-and-test.sh coin ON
```

## Packaging with CPack

With `-DSOWX_USE_CPACK=ON`, CPack configurations for several platforms are generated in
`<build>/cpack.d/` (Debian, Fedora, CentOS, RHEL, Windows, macOS). For example:

```sh
cmake -S . -B build -DSOWX_USE_CPACK=ON
cmake --build build --parallel "$(nproc)"
cpack --config build/cpack.d/debian.cmake
```

On Debian and Ubuntu the runtime package dependencies are computed by `dpkg-shlibdeps`, which
needs the `dpkg-dev` and `file` packages (`sudo apt install dpkg-dev file`) and a Coin
installed from a package; without them the packages are built without runtime dependencies
and CMake prints a warning.

## Known limitations

- **Viewers** use the parent window given by the application as their own widget: pass them a
  dedicated `wxPanel`.
- **Off-screen rendering** (`SoGuiSceneTexture2`) goes through a framebuffer object of SoWx,
  which needs a GL area already on screen; on Windows Coin's own off-screen context is used,
  which may draw nothing.
- **SGI Open Inventor:** the native `SoWxMaterialEditor` has not been verified yet;
  `getEditor()` of the color and material editors returns `NULL`, the mouse wheel does
  not zoom in the viewers, and off-screen rendering (print dialog files, `SoGuiSceneTexture2`)
  fails on Xvfb/Mesa (see [BUGS.txt](./BUGS.txt)).
- **Wayland:** native only with an EGL build of wxWidgets (see [Wayland](#wayland)); otherwise
  SoWx runs through XWayland.
- **wxWidgets X11 port:** no check buttons are available, which affects the examiner viewer.
- **Windows:** there is a memory leak at process exit, and the unit tests require a static
  build.
- **macOS:** support is in progress; the macOS CI job is experimental and does not block merges.

See [BUGS.txt](./BUGS.txt) for the known issues, [TODO](./TODO) for planned work and
[NEWS](./NEWS) for the changes of each release.

## Contributing and support

Bug reports and feature requests are welcome on the
[issue tracker](https://github.com/coin3d/sowx/issues). Pull requests are built (unit tests included, but not
run) by GitHub Actions on Linux (Coin and SGI Open Inventor, shared and static), Windows with Visual Studio and MSYS2 UCRT64
(shared and static) and, experimentally, macOS (Intel, and Apple Silicon with Coin and wxWidgets
of Homebrew).

## License

SoWx is released under the [BSD 3-Clause License](./LICENSE).
Authors are listed in [AUTHORS](./AUTHORS).
