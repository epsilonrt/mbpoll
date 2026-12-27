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
      git \
      gnupg \
      pkg-config \
      && rm -rf /var/lib/apt/lists/*

# libmodbus 3.1.7 or later and piduino (only for ARM) come from the Piduino APT repository
COPY piduino-key.asc /tmp/
RUN gpg --dearmor < /tmp/piduino-key.asc > /usr/share/keyrings/piduino-archive-keyring.gpg && \
    echo "deb [signed-by=/usr/share/keyrings/piduino-archive-keyring.gpg] http://apt.epsilonrt.fr bookworm piduino" \
      > /etc/apt/sources.list.d/piduino.list && \
    case "$(dpkg --print-architecture)" in arm*) piduino=libpiduino-dev ;; *) piduino= ;; esac && \
    apt-get update && \
    apt-get install -y --no-install-recommends libmodbus-dev $piduino && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
