set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/subfolder_list.py --directory /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/include --out-file /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/syscalls_subdirs.txt --trigger-file /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/syscalls_subdirs.trigger --create-links /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/syscalls_links
