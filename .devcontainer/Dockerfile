# SPDX-License-Identifier: Apache-2.0
# Dev container for price-master-examples.
#
# Arch-agnostic: the same Dockerfile builds on linux/amd64 and linux/arm64
# (and Apple Silicon via Docker Desktop). To force an architecture:
#   docker build --platform=linux/amd64  -t pme .devcontainer
#   docker build --platform=linux/arm64  -t pme .devcontainer
# or set "DEV_PLATFORM" and use the runArgs hook in devcontainer.json.
FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        ninja-build \
        git \
        clang \
        libboost-dev \
        libboost-test-dev \
        python3 \
    && rm -rf /var/lib/apt/lists/*

# QuantLib v1.38 is fetched + built from source by quantlib/CMakeLists.txt
# (FetchContent), so nothing QuantLib-specific is installed here — only Boost,
# which QuantLib needs. The first `./run_asian_compare.sh` is slow (it builds
# QuantLib once) and cached thereafter.
