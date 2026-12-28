# Build on a Linux ARM64 host or with Docker Buildx and an ARM64 builder.
FROM ubuntu:24.04 AS build
ENV PYTHONDONTWRITEBYTECODE=1
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    g++ pkg-config libsdl2-dev libstb-dev python3-pil fonts-dejavu-core fonts-dejavu-extra \
    fonts-noto-cjk icu-devtools && apt-get clean
WORKDIR /src
COPY . .
ARG JOBS=3
RUN QA_SMALL=1 python3 -u tools/build.py /build --jobs "$JOBS"
RUN python3 tests/profiles.py /build/screens && python3 tools/package.py /build /release && python3 tests/release.py /release /build

FROM scratch AS release
COPY --from=build /release/ /
