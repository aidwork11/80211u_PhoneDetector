set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/arch/arch/xtensa/core/startup
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_LOCAL_ONLY=1 -P cmake_install.cmake
