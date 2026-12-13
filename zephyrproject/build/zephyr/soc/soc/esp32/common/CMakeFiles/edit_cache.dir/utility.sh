set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/soc/soc/esp32/common
/opt/homebrew/bin/ccmake -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
