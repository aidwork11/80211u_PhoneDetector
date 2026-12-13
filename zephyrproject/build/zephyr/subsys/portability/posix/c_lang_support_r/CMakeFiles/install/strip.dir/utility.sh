set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/subsys/portability/posix/c_lang_support_r
/opt/homebrew/bin/cmake -DCMAKE_INSTALL_DO_STRIP=1 -P cmake_install.cmake
