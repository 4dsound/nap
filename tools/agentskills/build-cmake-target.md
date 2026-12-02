---
name: build-cmake-target
description: |
  Build a target in a cmake project in the current folder.
  
  Triggers when the user types:
  build <target>
---

## Steps

1. (Re)generate the cmake project:
'''
cmake -S . -B cmake_build_debug
'''
2. Build the target
cmake --build cmake_build_debug --target <target>
