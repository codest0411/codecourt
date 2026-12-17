FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    catch2 \
    cmake \
    git \
    libcli11-dev \
    libgit2-dev \
    libre2-dev \
    libspdlog-dev \
    ninja-build \
    nlohmann-json3-dev \
    pkg-config \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . /src

RUN cmake -S /src -B /src/build/linux -G Ninja \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_STANDARD=20 \
      -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCMAKE_CXX_EXTENSIONS=OFF \
      -DCODECOURT_BUILD_DESKTOP=OFF \
      -DCODECOURT_BUILD_TESTS=ON && \
    cmake --build /src/build/linux --parallel

ENTRYPOINT ["/src/build/linux/apps/cli/codecourt"]
CMD ["--help"]
