#!/usr/bin/bash

__scripts_dir="$(dirname $(realpath $0))"
__source_dir="$(realpath "$__scripts_dir/..")"
__build_dir="$__source_dir/build"

if !(command -v ninja &> /dev/null); then
  echo -e "\e[0;31mninja executable not found...\e[0;0m" >&2
  exit 1
fi

__cmake_config=
case $1 in
  d|debug|D|Debug)      { __cmake_config="Debug";   };;
  r|release|R|Release)  { __cmake_config="Release"; };;
  *) {
    echo "try:"
    echo "  $0 Debug   [other cmake options]"
    echo "  $0 Release [other cmake options]"
    exit 0
  }
esac

mkdir -p "$__build_dir"
cmake -B "$__build_dir" -G "Ninja Multi-Config"
cmake --build "$__build_dir" --config "$__cmake_config" "${@:2}"
