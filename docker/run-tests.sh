#!/usr/bin/env bash
#
# Runs the SoWx tests and some examples in the Docker image (Dockerfile):
#   wayland  on a headless Weston compositor, GTK on its Wayland backend
#            (no X server); screenshots of the examples
#   x11      on Xvfb, GTK on its X11 backend
#   all      both (default)
# Any other first argument is run as a command (e.g. bash).
#
# Logs and screenshots go to ${OUT_DIR}/<wayland|x11>. The exit code is not
# zero if a test fails or an example stops early.
#
# Environment:
#   OUT_DIR            output directory (default: /out)
#   BUILD_DIR          SoWx build directory (default: cmake_build_dir)
#   SOWX_WHEEL_PYTHON  Python of a virtual environment with the pivy-sowx
#                      wheel installed (python image): the wheel smoke test
#                      runs with it (X11)

set -uo pipefail

mode="${1:-all}"
case "${mode}" in
    all|wayland|x11) ;;
    *) exec "$@" ;;
esac

readonly out_root="${OUT_DIR:-/out}"
readonly build_dir="$(realpath "${BUILD_DIR:-cmake_build_dir}")"
readonly bin_dir="${build_dir}/bin"
readonly data_dir="$(realpath test-code/data 2>/dev/null || pwd)"  # scenes of the examples
readonly examples="examinerviewer materialeditor materialeditor_embedded coloreditor planeviewer walkviewer tripleview slidersets printdialog"

export LIBGL_ALWAYS_SOFTWARE=1
export XDG_RUNTIME_DIR=/tmp/xdg-runtime
mkdir -p "${XDG_RUNTIME_DIR}" && chmod 700 "${XDG_RUNTIME_DIR}"

status=0

echo "== Versions"
wx-config --version-full 2>/dev/null | sed 's/^/wxWidgets /'
grep -E "^SOWX_(USE_OIV|WX_GLCANVAS_EGL|COIN_EGLGLUE):" "${build_dir}/CMakeCache.txt"

# Unit and interactive tests, then each example for a few seconds (crash
# check, screenshot with the given command if any).
# $1: label, $2: screenshot command run in the output directory (or empty)
run_suite() {
    local label="$1" screenshot="$2"
    local out="${out_root}/${label}"
    mkdir -p "${out}"

    echo "== Tests (${label})"
    ctest --test-dir "${build_dir}" --output-on-failure --timeout 300 \
        2>&1 | tee "${out}/ctest.log"
    [ "${PIPESTATUS[0]}" -eq 0 ] || status=1

    echo "== Examples (${label})"
    local example exe pid rc
    for example in ${examples}; do
        exe="${bin_dir}/${example}"
        [ -x "${exe}" ] || { echo "${example}: not built"; continue; }
        # COIN_DEBUG_GLGLUE: Coin logs which GL binding (EGL or GLX) it uses
        (cd "${data_dir}" && exec env COIN_DEBUG_GLGLUE=1 "${exe}") \
            > "${out}/${example}.log" 2>&1 &
        pid=$!
        sleep 6
        if kill -0 "${pid}" 2> /dev/null; then
            if [ -n "${screenshot}" ]; then
                (cd "${out}" && eval "${screenshot}" "${example}") > /dev/null 2>&1
            fi
            kill "${pid}" 2> /dev/null
            wait "${pid}" 2> /dev/null
            echo "${example}: running after 6 s$( [ -e "${out}/${example}.png" ] && echo ", screenshot ${label}/${example}.png")"
        else
            wait "${pid}"
            rc=$?
            echo "${example}: exited early with code ${rc} (see ${label}/${example}.log)"
            status=1
        fi
    done

    # The installed wheel (python image), outside the source tree so that
    # the module comes from the virtual environment
    if [ -n "${SOWX_WHEEL_PYTHON:-}" ] && [ "${label}" = x11 ]; then
        echo "== Wheel smoke test (${label})"
        local smoke
        smoke="$(realpath python/tools/wheel_smoke.py)"
        (cd /tmp && "${SOWX_WHEEL_PYTHON}" "${smoke}") > "${out}/wheel_smoke.log" 2>&1
        rc=$?
        grep -E "^(pivy.gui.sowx from|SoWx )" "${out}/wheel_smoke.log"
        [ "${rc}" -eq 0 ] || { echo "wheel smoke test failed (see ${label}/wheel_smoke.log)"; status=1; }
    fi
}

# Wayland: headless Weston, software rendering; --debug enables the
# screenshooter (weston-screenshooter writes wayland-screenshot-*.png).
wayland_screenshot() {
    weston-screenshooter && for f in wayland-screenshot-*.png; do
        [ -e "$f" ] && mv "$f" "$1.png"
    done
}

run_wayland() {
    local socket=wayland-1
    mkdir -p "${out_root}/wayland"
    # Weston 10 and later: --backend=headless --renderer=pixman; Weston 9
    # (Ubuntu 24.04): headless-backend.so --use-pixman.
    local backend_args=(--backend=headless --renderer=pixman)
    local weston_major
    weston_major="$(weston --version 2> /dev/null | sed -n 's/^weston \([0-9]*\)\..*/\1/p')"
    if [ "${weston_major:-10}" -lt 10 ]; then
        backend_args=(--backend=headless-backend.so --use-pixman)
    fi
    weston "${backend_args[@]}" --width=1280 --height=1024 \
           --socket="${socket}" --idle-time=0 --debug \
           > "${out_root}/wayland/weston.log" 2>&1 &
    local weston_pid=$!
    for _ in $(seq 1 50); do
        [ -S "${XDG_RUNTIME_DIR}/${socket}" ] && break
        sleep 0.2
    done
    if [ ! -S "${XDG_RUNTIME_DIR}/${socket}" ]; then
        echo "Weston did not start, see wayland/weston.log" >&2
        status=1
        return
    fi
    (
        unset DISPLAY
        export WAYLAND_DISPLAY="${socket}" GDK_BACKEND=wayland
        run_suite wayland wayland_screenshot
        exit "${status}"
    ) || status=1
    kill "${weston_pid}" 2> /dev/null
    wait "${weston_pid}" 2> /dev/null
}

# X11: Xvfb started here (xvfb-run is a sh script: it would lose the
# functions of this script).
run_x11() {
    local display=:99
    mkdir -p "${out_root}/x11"
    Xvfb "${display}" -screen 0 1280x1024x24 -nolisten tcp \
         > "${out_root}/x11/xvfb.log" 2>&1 &
    local xvfb_pid=$!
    for _ in $(seq 1 50); do
        [ -e "/tmp/.X11-unix/X${display#:}" ] && break
        sleep 0.2
    done
    if [ ! -e "/tmp/.X11-unix/X${display#:}" ]; then
        echo "Xvfb did not start, see x11/xvfb.log" >&2
        status=1
        return
    fi
    (
        unset WAYLAND_DISPLAY
        export DISPLAY="${display}" GDK_BACKEND=x11
        run_suite x11 ""
        exit "${status}"
    ) || status=1
    kill "${xvfb_pid}" 2> /dev/null
    wait "${xvfb_pid}" 2> /dev/null
}

case "${mode}" in
    wayland) run_wayland ;;
    x11)     run_x11 ;;
    all)     run_wayland; run_x11 ;;
esac

echo "== Result: $([ "${status}" -eq 0 ] && echo OK || echo FAILED)"
exit "${status}"
