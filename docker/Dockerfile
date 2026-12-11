# Build/test/analysis image for the project (CLAUDE.md "4. 개발 환경").
#   docker build -t claudecodeclang docker/
#   docker run --rm -v "${PWD}:/work" -w /work claudecodeclang <command>
#
# Tool versions are pinned here. When you change one, update CLAUDE.md too.
FROM ubuntu:24.04

ARG LLVM_VERSION=23
ARG LIZARD_VERSION=1.26.1
ENV DEBIAN_FRONTEND=noninteractive

# Base tools + LLVM apt repository key
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates curl gnupg git python3 python3-pip \
    && install -d /etc/apt/keyrings \
    && curl -fsSL https://apt.llvm.org/llvm-snapshot.gpg.key \
       | gpg --dearmor -o /etc/apt/keyrings/llvm.gpg \
    && echo "deb [signed-by=/etc/apt/keyrings/llvm.gpg] http://apt.llvm.org/noble/ llvm-toolchain-noble-${LLVM_VERSION} main" \
       > /etc/apt/sources.list.d/llvm.list \
    && rm -rf /var/lib/apt/lists/*

# Compiler, coverage, build, test, analysis tools
#  - clang/llvm: C11 build, llvm-profdata/llvm-cov (MC/DC); libclang-rt: profile runtime for coverage
#  - libstdc++/g++: C++ standard library for Google Test code compiled by clang++
#  - cmake/ninja: build, ctest: test runner
#  - libgtest-dev/libgmock-dev: Google Test / Google Mock
#  - cppcheck: static analysis, cloc: comment ratio, cbmc (+ bundled MiniSat): MC/DC test generation
#  - doxygen: API documentation from the Doxygen comments (CLAUDE.md 2.4)
RUN apt-get update && apt-get install -y --no-install-recommends \
        clang-${LLVM_VERSION} llvm-${LLVM_VERSION} lld-${LLVM_VERSION} clang-tidy-${LLVM_VERSION} \
        libclang-rt-${LLVM_VERSION}-dev \
        g++ libstdc++-14-dev \
        cmake ninja-build \
        libgtest-dev libgmock-dev \
        cppcheck cloc cbmc doxygen \
    && rm -rf /var/lib/apt/lists/*

# Unversioned tool names (clang, llvm-cov, ...) point at the pinned LLVM
RUN for t in clang clang++ clang-tidy llvm-cov llvm-profdata llvm-cxxfilt ld.lld; do \
        ln -sf "/usr/bin/${t}-${LLVM_VERSION}" "/usr/local/bin/${t}"; \
    done

# Lizard (cyclomatic complexity / function length)
RUN pip3 install --no-cache-dir --break-system-packages "lizard==${LIZARD_VERSION}"

ENV CC=clang CXX=clang++
WORKDIR /work

# Print tool versions: docker run --rm claudecodeclang versions
RUN printf '#!/bin/sh\nclang --version | head -1\nllvm-cov --version | grep -m1 -i version\ncmake --version | head -1\necho "ninja $(ninja --version)"\ncppcheck --version\necho "lizard $(lizard --version)"\necho "cloc $(cloc --version)"\necho "cbmc $(cbmc --version)"\necho "doxygen $(doxygen --version)"\ndpkg-query -W -f "googletest \${Version}\\n" libgtest-dev\n' \
        > /usr/local/bin/versions && chmod +x /usr/local/bin/versions
