#!/usr/bin/env bash
#
# Configure, build, install and test SoWx, then build a small stand-alone
# project against the installed package. Used by the CI on Linux and macOS,
# and runnable locally to reproduce a CI failure.
#
# Usage: build-and-test.sh <coin|oiv> <ON|OFF>
#   1st argument: Inventor implementation (Coin or SGI Open Inventor)
#   2nd argument: build shared libraries (ON) or static libraries (OFF)
#
# Optional environment variables:
#   SOWX_CI_PREFIX_PATH  extra CMAKE_PREFIX_PATH entries (e.g. the Coin prefix)
#   SOWX_CI_BUILD_DIR    build directory           (default: cmake_build_dir)
#   SOWX_CI_INSTALL_DIR  install directory         (default: cmake_install_dir)
#   SOWX_CI_SMOKE_DIR    smoke test build directory (default: installed-package-smoke)
#   SOWX_CI_UNIT_TESTS   build and run the unit tests (default: ON). Set it to
#                        OFF for shared builds on Windows (MinGW): the tests
#                        use internal classes that the DLL does not export.
#   SOWX_CI_RUN_TESTS    run the unit tests after building them (default: ON).
#                        The CI workflow sets it to OFF: tests are built only.
#   SOWX_CI_PYTHON       build the Python binding pivy.gui.sowx and its
#                        python_* tests (default: OFF). Needs SWIG, pivy,
#                        wxPython and pytest built on the same Coin and
#                        wxWidgets as SoWx. The module is installed in
#                        <install dir>/lib/python3/dist-packages/pivy/gui.

set -euo pipefail

readonly backend="${1:?usage: build-and-test.sh <coin|oiv> <ON|OFF>}"
readonly shared_libs="${2:?usage: build-and-test.sh <coin|oiv> <ON|OFF>}"

case "${backend}" in
  coin) use_oiv=OFF ;;
  oiv)  use_oiv=ON ;;
  *) echo "Backend must be coin or oiv, got: ${backend}" >&2; exit 2 ;;
esac
case "${shared_libs}" in
  ON|OFF) ;;
  *) echo "Shared libs must be ON or OFF, got: ${shared_libs}" >&2; exit 2 ;;
esac

readonly repository_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
readonly build_dir="${SOWX_CI_BUILD_DIR:-${repository_dir}/cmake_build_dir}"
readonly install_dir="${SOWX_CI_INSTALL_DIR:-${repository_dir}/cmake_install_dir}"
readonly smoke_build_dir="${SOWX_CI_SMOKE_DIR:-${repository_dir}/installed-package-smoke}"
readonly prefix_path="${SOWX_CI_PREFIX_PATH:-}"
readonly unit_tests="${SOWX_CI_UNIT_TESTS:-ON}"
case "${unit_tests}" in
  ON|OFF) ;;
  *) echo "SOWX_CI_UNIT_TESTS must be ON or OFF, got: ${unit_tests}" >&2; exit 2 ;;
esac
readonly run_tests="${SOWX_CI_RUN_TESTS:-ON}"
case "${run_tests}" in
  ON|OFF) ;;
  *) echo "SOWX_CI_RUN_TESTS must be ON or OFF, got: ${run_tests}" >&2; exit 2 ;;
esac
readonly python_binding="${SOWX_CI_PYTHON:-OFF}"
case "${python_binding}" in
  ON|OFF) ;;
  *) echo "SOWX_CI_PYTHON must be ON or OFF, got: ${python_binding}" >&2; exit 2 ;;
esac

generator=()
if command -v ninja > /dev/null; then
  generator=(-G Ninja)
fi

echo "::group::Configure"
cmake -S "${repository_dir}" -B "${build_dir}" ${generator[@]+"${generator[@]}"} \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="${install_dir}" \
  -DCMAKE_PREFIX_PATH="${prefix_path}" \
  -DSOWX_USE_OIV="${use_oiv}" \
  -DSOWX_BUILD_SHARED_LIBS="${shared_libs}" \
  -DSOWX_BUILD_TESTS=ON \
  -DSOWX_BUILD_UNIT_TESTS="${unit_tests}" \
  -DSOWX_BUILD_PYTHON="${python_binding}" \
  -DSOWX_PYTHON_INSTALL_DIR=lib/python3/dist-packages
echo "::endgroup::"

echo "::group::Build and install"
cmake --build "${build_dir}" --target install --config Release --parallel
echo "::endgroup::"

if [[ "${unit_tests}" == "ON" && "${run_tests}" == "ON" ]]; then
  echo "::group::Unit tests"
  # --no-tests=error: fail if no test was built, instead of reporting
  # success without testing anything. Without Boost only the Boost.Test
  # unit tests are skipped: the Boost-free tests still run.
  # --timeout: a test waiting on a dialog must fail, not block the job.
  ctest_args=(--test-dir "${build_dir}" -C Release --output-on-failure --no-tests=error --timeout 300)
  # Log each Boost.Test suite and case, to see where a test stopped.
  export BOOST_TEST_LOG_LEVEL="${BOOST_TEST_LOG_LEVEL:-test_suite}"
  if [[ "$(uname -s)" == "Linux" && -z "${DISPLAY:-}" ]]; then
    # The tests create wxWidgets windows, so they need an X server: use a
    # virtual one with Mesa software rendering (no GPU on the runners).
    LIBGL_ALWAYS_SOFTWARE=1 \
      xvfb-run -a --server-args="-screen 0 1280x1024x24 -nolisten tcp" \
        ctest "${ctest_args[@]}"
  elif [[ "$(uname -s)" == "Darwin" ]]; then
    # A crash only says "memory access violation": print the stack of the
    # first crashing viewer test with lldb (Boost.Test must not catch the
    # signal), then fail.
    if ! ctest "${ctest_args[@]}"; then
      echo "::group::Backtrace of test_sowx_viewers"
      lldb --batch -o run -k "thread backtrace all" -k quit -- \
        "${build_dir}/bin/test_sowx_viewers" --catch_system_errors=no \
        --run_test=TestSoWxFullViewer/shouldSetTheRightWheelLabels || true
      echo "::endgroup::"
      exit 1
    fi
  else
    ctest "${ctest_args[@]}"
  fi
  echo "::endgroup::"
fi

# The installed package configuration always looks for Coin, so the
# installed-package check only applies to the Coin build.
if [[ "${backend}" == "coin" ]]; then
  echo "::group::Installed package smoke test"
  cmake -S "${repository_dir}/testsuite/installed-package-smoke" \
    -B "${smoke_build_dir}" ${generator[@]+"${generator[@]}"} \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="${install_dir};${prefix_path}"
  cmake --build "${smoke_build_dir}" --config Release --parallel
  echo "::endgroup::"
fi
