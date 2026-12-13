set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/modules/mbedtls/mbedtls/tf-psa-crypto/include
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_LOCAL_ONLY=1 -P cmake_install.cmake
