# Smoke test for an installed SoWx package.
#
# This is a stand-alone project, not part of the SoWx build: it checks
# that a consumer can find an installed SoWx with find_package() and
# build and link a small application against the exported SoWx::SoWx
# target.
#
# Usage:
#   cmake -S testsuite/installed-package-smoke -B smoke-build \
#         -DCMAKE_PREFIX_PATH="<SoWx install prefix>;<Coin prefix>"
#   cmake --build smoke-build

cmake_minimum_required(VERSION 3.11)
project(SoWxInstalledPackageSmoke CXX)

find_package(SoWx REQUIRED)

if(NOT TARGET SoWx::SoWx)
  message(FATAL_ERROR "The installed SoWx package does not provide the SoWx::SoWx target.")
endif()
message(STATUS "Found SoWx ${SoWx_VERSION}")

add_executable(sowx-smoke main.cpp)
target_link_libraries(sowx-smoke PRIVATE SoWx::SoWx)
