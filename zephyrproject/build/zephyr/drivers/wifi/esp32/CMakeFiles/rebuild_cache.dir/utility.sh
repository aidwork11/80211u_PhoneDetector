set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/drivers/wifi/esp32
/opt/homebrew/bin/cmake --regenerate-during-build -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
