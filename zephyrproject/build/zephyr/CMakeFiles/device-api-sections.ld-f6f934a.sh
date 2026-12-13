set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/gen_iter_sections.py --alignment 4 --input /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/struct_tags.json --tag __subsystem --ld-output /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/device-api-sections.ld --cmake-output /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/device-api-sections.cmake
