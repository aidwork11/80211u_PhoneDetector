set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/soc/soc/esp32/common
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_DO_STRIP=1 -P cmake_install.cmake
