set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/lib/libc/picolibc
/opt/homebrew/bin/ccmake -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
