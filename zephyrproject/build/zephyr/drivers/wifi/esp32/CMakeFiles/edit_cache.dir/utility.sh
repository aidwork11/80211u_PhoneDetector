set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/drivers/wifi/esp32
/opt/homebrew/bin/ccmake -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
