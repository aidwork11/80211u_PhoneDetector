set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/arch/arch/xtensa/core/startup
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_DO_STRIP=1 -P cmake_install.cmake
