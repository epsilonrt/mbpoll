# Image used to build the Debian packages: Debian bookworm for amd64 and arm64,
# Raspbian bookworm for armhf, whose packages run on every Raspberry Pi
ARG BASE_IMAGE=debian:bookworm
FROM ${BASE_IMAGE}

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
      build-essential \
      ca-certificates \
      cmake \
      fakeroot \
      file \
      git \
      && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
