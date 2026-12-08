# Build and test SoWx in a clean Ubuntu image, with the same steps as the
# Linux CI job (.github/workflows/continuous-integration-workflow.yml).
#
#   docker build -t sowx .
#   docker run --rm sowx          # runs the tests on a virtual framebuffer
#
# The submodules (src/Inventor/Wx/common is required) must be checked out
# before building: git submodule update --init --recursive
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# Compiler, build tools, wxWidgets (GTK 3) and OpenGL development files,
# the Boost headers for the unit tests, Xvfb and Mesa software rendering
# for the tests.
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    git \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    freeglut3-dev \
    libglu1-mesa-dev \
    libwxgtk3.2-dev \
    libboost-dev \
    xvfb \
    xauth \
    libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

ARG COIN_VERSION=4.0.9

# Coin
RUN git clone --depth 1 --branch v${COIN_VERSION} https://github.com/coin3d/coin.git /tmp/coin \
    && cmake -S /tmp/coin -B /tmp/coin/build -G Ninja \
         -DCMAKE_BUILD_TYPE=Release \
         -DCOIN_BUILD_TESTS=OFF \
    && cmake --build /tmp/coin/build --target install \
    && rm -rf /tmp/coin \
    && ldconfig

WORKDIR /app
COPY . .

# Configure, build and install SoWx with the test programs and tests, and
# check the installed package; the tests run when the container starts
# (they need Xvfb).
RUN SOWX_CI_RUN_TESTS=OFF .github/scripts/build-and-test.sh coin ON

ENV LIBGL_ALWAYS_SOFTWARE=1 GDK_BACKEND=x11
CMD ["xvfb-run", "-a", "--server-args=-screen 0 1280x1024x24 -nolisten tcp", \
     "ctest", "--test-dir", "cmake_build_dir", "--output-on-failure", "--timeout", "300"]
