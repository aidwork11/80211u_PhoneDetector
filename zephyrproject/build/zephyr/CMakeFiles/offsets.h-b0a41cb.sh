set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/gen_offset_header.py -i /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/CMakeFiles/offsets.dir/./arch/xtensa/core/offsets/offsets.c.obj -o /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/offsets.h
