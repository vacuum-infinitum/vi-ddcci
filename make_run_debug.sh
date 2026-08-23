#!/usr/bin/bash

make -j$(nproc) -s NDEBUG=0 \
  && \
  VI_DDCCI_CACHE_PREFIX=$(realpath "./.build") \
  ./.build/debug/vi-ddcci "$@"
