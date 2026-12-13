set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/kernel/sys
/opt/homebrew/bin/ccmake -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
