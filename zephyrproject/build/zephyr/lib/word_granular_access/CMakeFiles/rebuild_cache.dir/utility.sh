set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/lib/word_granular_access
/opt/homebrew/bin/cmake --regenerate-during-build -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
