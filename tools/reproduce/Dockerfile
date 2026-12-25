# A container that reproduces paper A of GENESIS through the AIVERSE engine.
#
#   docker build -f tools/reproduce/Dockerfile -t genesis-reproduce .
#   docker run --rm -v "$PWD/paper:/genesis/paper" genesis-reproduce            # whole CTest + figures
#   docker run --rm -v "$PWD/paper:/genesis/paper" genesis-reproduce --tests science
#
# The engine is fetched at the revision pinned in AGENTS.md when the image is
# built, so the image alone (no network) reruns everything. Same toolchain as CI.
FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive LANG=C.UTF-8
RUN apt-get update -q \
 && apt-get install -y -q --no-install-recommends ca-certificates git cmake ninja-build g++ python3 python3-pip \
 && rm -rf /var/lib/apt/lists/*
COPY tools/reproduce/requirements.txt /tmp/requirements.txt
RUN python3 -m pip install --no-cache-dir --break-system-packages -r /tmp/requirements.txt usd-core
COPY . /genesis
ENV REPRODUCE_ROOT=/work AIVERSE_ROOT=/work/aiverse
RUN rev="$(grep -oE '[0-9a-f]{40}' /genesis/AGENTS.md | head -1)" \
 && git init -q "$AIVERSE_ROOT" \
 && git -C "$AIVERSE_ROOT" remote add origin https://github.com/chromealex/AIVERSE.git \
 && git -C "$AIVERSE_ROOT" fetch -q --depth 1 origin "$rev" \
 && git -C "$AIVERSE_ROOT" checkout -q FETCH_HEAD
WORKDIR /genesis
ENTRYPOINT ["tools/reproduce/reproduce.sh"]
