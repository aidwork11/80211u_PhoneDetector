set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/arch/arch/xtensa/core
/opt/homebrew/bin/ccmake -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
