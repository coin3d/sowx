# pivy.gui.sowx

Python binding of [SoWx](https://github.com/coin3d/sowx), the wxWidgets GUI
binding of Coin3D, for [pivy](https://github.com/coin3d/pivy) users. It
has the shape of `pivy.gui.soqt`:

```python
import wx
from pivy import coin
from pivy.gui import sowx

app = wx.App()
frame = wx.Frame(None, title="SoWx + pivy")

root = coin.SoSeparator()
root.addChild(coin.SoPerspectiveCamera())
root.addChild(coin.SoDirectionalLight())
root.addChild(coin.SoCone())

viewer = sowx.SoWxExaminerViewer(frame)   # a wxPython frame as parent
viewer.setSceneGraph(root)                # pivy nodes, no conversion
viewer.show()
frame.Show()
app.MainLoop()                            # the loop of wxPython
```

- Coin objects are the ones of `pivy.coin`, shared without copies.
- `wxWindow` / `wxEvent` arguments and results are wxPython (Phoenix)
  objects: `viewer.getGLWidget()` is a `wx.Window`, the event callback of a
  render area receives `wx.MouseEvent`, `wx.KeyEvent`, ...
- The first component initializes SoWx on the running `wx.App`.
  `SoWx.init(frame)` does it explicitly; without a `wx.App`,
  `SoWx.init(name)` builds the application and its main window and
  `SoWx.mainLoop()` runs the loop (it releases the GIL).
- Callbacks are Python callables `func(user, ...)`, as in pivy:

  | C++ | Python callback |
  |---|---|
  | `SoWxRenderArea::setEventCallback` | `func(user, wx_event) -> bool` (true: handled) |
  | `SoWxComponent::setWindowCloseCallback` | `func(user, component)` |
  | `SoWxViewer::add/removeStart/FinishCallback` | `func(user, viewer)` |
  | `SoWxColorEditor::add/removeColorChangedCallback` | `func(user, SbColor)` |
  | `SoWxMaterialEditor::add/removeMaterialChangedCallback` | `func(user, SoMaterial)` |
  | `SoWxDirectionalLightEditor::add/removeLightChangedCallback` | `func(user, SoDirectionalLight)` |
  | `SoWxMaterialList::add/removeCallback` | `func(user, SoMaterial)` |
  | `SoWxSlider::add/removeCallback` | `func(user, title, value)` |
  | `SoWxPrintDialog::setBefore/AfterPrintCallback` | `func(user, dialog)` |
  | `SoWxClipboard::paste` | `func(user, SoPathList)`, once |

  The single slot setters accept `None` to clear the callback.
- Out parameters are returned: `getAntialiasing()` → `(smoothing, passes)`,
  `SoWxSlider.getRange()` → `(min, max)`, `getPointSizeLimits()` →
  `((min, max), granularity)`, `SoWx.getVersionInfo()` → `(major, minor, micro)`.
- Not exposed: `SoWxDevice.enable()/disable()` (empty in SoWx: the devices
  get their events from the render area), `SoWx.setFatalErrorHandler`,
  `SoWxThumbWheel` (a `wx.Panel`), the Spacenav device.

Examples: [examples/](examples).

## Build and install

The module is built with SoWx, from the same tree:

```sh
cmake -S . -B build -DSOWX_BUILD_PYTHON=ON
cmake --build build -j3
xvfb-run -a ctest --test-dir build -R python_     # the binding tests
cmake --install build --component python          # next to the installed pivy
```

Requirements: SWIG 4, the Python development files, pivy (its SWIG
interface files are downloaded at the tag of the installed pivy, or taken
from `-DPIVY_SOURCE_DIR=<pivy checkout>`), wxPython built on the same
wxWidgets as SoWx (one wxWidgets runtime in the process), pytest for the
tests. `-DSOWX_PYTHON_GENERATE_PYI=ON` also writes the type stubs
`sowx.pyi` (needs mypy).

A wheel, with libSoWx inside, is built by scikit-build-core:

```sh
pip wheel --no-deps python/
```

The wheel requires `pivy>=0.6.8` and `wxPython>=4.1`, built on the same
Coin and wxWidgets libraries as SoWx (e.g. the packages of the
distribution: `python3 -m venv --system-site-packages` sees them). It
installs `pivy/gui/sowx.py` next to pivy's own modules; when pivy lives
in another `site-packages` (a virtual environment on the system pivy), an
import hook (`pivy_gui_sowx.pth`) makes `pivy.gui.sowx` importable anyway.
