set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/cmake/usage
/opt/homebrew/bin/cmake -DZEPHYR_BASE=/Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr -DCMAKE_MAKE_PROGRAM=/opt/homebrew/bin/ninja -P /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/cmake/usage/usage.cmake
