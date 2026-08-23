#!/usr/bin/bash

make -j$(nproc) -s NDEBUG=1 \
  && \
  VI_DDCCI_CACHE_PREFIX=$(realpath "./.build") \
  ./.build/release/vi-ddcci "$@"
