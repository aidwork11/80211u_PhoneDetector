set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/lib/uuid
/opt/homebrew/bin/ccmake -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
