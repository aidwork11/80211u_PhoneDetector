set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/lib/word_granular_access
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_DO_STRIP=1 -P cmake_install.cmake
