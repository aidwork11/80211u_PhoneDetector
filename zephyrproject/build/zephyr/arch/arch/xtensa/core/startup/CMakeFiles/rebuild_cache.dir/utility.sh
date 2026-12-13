set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/arch/arch/xtensa/core/startup
/opt/homebrew/bin/cmake --regenerate-during-build -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
