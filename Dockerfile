# Build and test SoWx in a clean Ubuntu 26.04 image. Two images:
#   coin (default)  the latest wxWidgets and Coin built from source with EGL,
#                   so that SoWx runs both on X11 and natively on Wayland
#   oiv             SGI Open Inventor and wxWidgets from the Ubuntu packages
#                   (GLX only), as the "SGI Open Inventor" CI job
#
#   git submodule update --init --recursive
#   docker build -t sowx .
#   docker run --rm -v "$PWD/docker-out:/out" sowx           # Wayland and X11
#   docker run --rm -v "$PWD/docker-out:/out" sowx wayland   # Weston only
#   docker run --rm -v "$PWD/docker-out:/out" sowx x11       # Xvfb only
#   docker run --rm -it sowx bash                            # a shell
#
#   docker build -t sowx-oiv --target oiv .
#   docker run --rm -v "$PWD/docker-out:/out" sowx-oiv       # X11 only
#
# The tests run on a headless Weston compositor (Wayland) and on Xvfb (X11),
# with Mesa software rendering; the screenshots of the examples (Wayland)
# and the logs are written to /out. See README.md, section Docker.

# Common to both images: build tools, Boost headers for the unit tests,
# Xvfb and Mesa software rendering to run the tests.
FROM ubuntu:26.04 AS base

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    git \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    libboost-dev \
    xvfb \
    xauth \
    libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# SGI Open Inventor (inventor-dev) with the wxWidgets packages of Ubuntu,
# which use GLX: the tests run on X11 only.
FROM base AS oiv

RUN apt-get update && apt-get install -y --no-install-recommends \
    libwxgtk3.2-dev \
    inventor-dev \
    libnotify-dev \
    && rm -rf /var/lib/apt/lists/*

COPY . .

RUN SOWX_CI_RUN_TESTS=OFF .github/scripts/build-and-test.sh oiv ON

ENTRYPOINT ["docker/run-tests.sh"]
CMD ["x11"]

# Coin (default image): GTK 3, Wayland, EGL and OpenGL development files for
# wxWidgets; X11 and GLU for Coin (built with GLX and EGL); Weston to run
# the tests on Wayland.
FROM base AS coin

RUN apt-get update && apt-get install -y --no-install-recommends \
    libgtk-3-dev \
    libwayland-dev \
    wayland-protocols \
    libegl-dev \
    libgl-dev \
    libglu1-mesa-dev \
    libx11-dev \
    weston \
    libegl-mesa0 \
    && rm -rf /var/lib/apt/lists/*

ARG WX_VERSION=3.3.4
ARG COIN_VERSION=4.0.10

# wxWidgets with the EGL OpenGL canvas (required on Wayland)
RUN git clone --depth 1 --branch v${WX_VERSION} --recurse-submodules --shallow-submodules \
         https://github.com/wxWidgets/wxWidgets.git /tmp/wx \
    && cmake -S /tmp/wx -B /tmp/wx/build -G Ninja \
         -DCMAKE_BUILD_TYPE=Release \
         -DwxBUILD_TOOLKIT=gtk3 \
         -DwxUSE_OPENGL=ON \
         -DwxUSE_GLCANVAS_EGL=ON \
         -DwxBUILD_SAMPLES=OFF \
         -DwxBUILD_TESTS=OFF \
         -DwxBUILD_DEMOS=OFF \
    && cmake --build /tmp/wx/build --target install \
    && rm -rf /tmp/wx \
    && ldconfig

# Coin with EGL (COIN_BUILD_EGL) and GLX
RUN git clone --depth 1 --branch v${COIN_VERSION} https://github.com/coin3d/coin.git /tmp/coin \
    && cmake -S /tmp/coin -B /tmp/coin/build -G Ninja \
         -DCMAKE_BUILD_TYPE=Release \
         -DCOIN_BUILD_EGL=ON \
         -DCOIN_BUILD_TESTS=OFF \
    && cmake --build /tmp/coin/build --target install \
    && rm -rf /tmp/coin \
    && ldconfig

COPY . .

# Configure (EGL is enabled automatically: SOWX_BUILD_EGL=AUTO), build and
# install SoWx with the test programs and the unit tests, and build a small
# project against the installed package, as the Linux CI job does. The
# tests run when the container starts.
RUN SOWX_CI_RUN_TESTS=OFF .github/scripts/build-and-test.sh coin ON

ENTRYPOINT ["docker/run-tests.sh"]
CMD ["all"]
