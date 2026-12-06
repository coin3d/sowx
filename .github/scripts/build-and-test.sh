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
  -DSOWX_BUILD_UNIT_TESTS=ON
echo "::endgroup::"

echo "::group::Build and install"
cmake --build "${build_dir}" --target install --config Release --parallel
echo "::endgroup::"

echo "::group::Unit tests"
if [[ "$(uname -s)" == "Linux" && -z "${DISPLAY:-}" ]]; then
  # The tests create wxWidgets windows, so they need an X server: use a
  # virtual one with Mesa software rendering (no GPU on the runners).
  LIBGL_ALWAYS_SOFTWARE=1 \
    xvfb-run -a --server-args="-screen 0 1280x1024x24 -nolisten tcp" \
      ctest --test-dir "${build_dir}" -C Release --output-on-failure
else
  ctest --test-dir "${build_dir}" -C Release --output-on-failure
fi
echo "::endgroup::"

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
