set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build
/opt/homebrew/bin/cmake -DBINARY_DIR=/Users/aidanworkman/Documents/RasPi/zephyrproject/build -DSOURCE_DIR=/Users/aidanworkman/Documents/RasPi/hs20_ap -P /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/cmake/pristine.cmake
