set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/lib/heap
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/gen_offset_header.py -i /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/lib/heap/CMakeFiles/heap_constants.dir/./heap_constants.c.obj -o /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/heap_constants.h
