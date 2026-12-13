set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/check_init_priorities.py --elf-file=/Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/zephyr.elf --initlevels
