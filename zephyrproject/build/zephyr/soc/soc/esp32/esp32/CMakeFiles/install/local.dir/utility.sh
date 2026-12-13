set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/soc/soc/esp32/esp32
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_LOCAL_ONLY=1 -P cmake_install.cmake
