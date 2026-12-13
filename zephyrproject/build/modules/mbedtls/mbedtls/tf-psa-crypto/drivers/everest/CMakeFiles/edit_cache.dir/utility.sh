set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/modules/mbedtls/mbedtls/tf-psa-crypto/drivers/everest
/opt/homebrew/bin/ccmake -S$(CMAKE_SOURCE_DIR) -B$(CMAKE_BINARY_DIR)
