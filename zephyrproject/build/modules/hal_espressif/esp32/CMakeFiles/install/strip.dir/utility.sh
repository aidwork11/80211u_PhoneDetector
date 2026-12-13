set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/modules/hal_espressif/esp32
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_DO_STRIP=1 -P cmake_install.cmake
