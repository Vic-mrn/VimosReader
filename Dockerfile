FROM devkitpro/devkita64:latest

RUN apt-get update && apt-get install -y --no-install-recommends \
    make \
    python3 \
    python3-pil \
    pkg-config \
    && rm -rf /var/lib/apt/lists/*

RUN dkp-pacman -Syu --noconfirm \
    switch-pkg-config \
    switch-sdl2 \
    switch-sdl2_image \
    switch-sdl2_ttf \
    switch-libarchive \
    switch-mupdf \
    && dkp-pacman -Scc --noconfirm

WORKDIR /src

CMD ["bash", "-lc", "python3 scripts/make_icon.py && make -j$(nproc)"]
