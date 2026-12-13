set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/opt/homebrew/bin/cmake -DZEPHYR_BASE=/Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr -DOUT_FILE=/Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/version.h -DVERSION_TYPE=KERNEL -DVERSION_FILE=/Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/VERSION -DKERNEL_VERSION_CUSTOMIZATION="" -P /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/cmake/gen_version_h.cmake
