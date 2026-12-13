set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/modules/mbedtls/mbedtls/library
/opt/homebrew/bin/cmake -E copy_if_different /Users/aidanworkman/Documents/RasPi/zephyrproject/build/modules/mbedtls/mbedtls/tf-psa-crypto/core/libtfpsacrypto.a libtfpsacrypto.a
/opt/homebrew/bin/cmake -E copy_if_different /Users/aidanworkman/Documents/RasPi/zephyrproject/build/modules/mbedtls/mbedtls/tf-psa-crypto/core/libtfpsacrypto.a libmbedcrypto.a
