set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/lib/mem_blocks
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_DO_STRIP=1 -P cmake_install.cmake
