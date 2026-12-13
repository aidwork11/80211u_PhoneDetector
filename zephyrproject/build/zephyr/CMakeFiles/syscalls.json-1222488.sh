set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/parse_syscalls.py --scan /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/include --scan /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/drivers --scan /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/subsys/net --json-file /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/syscalls.json --tag-struct-file /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/struct_tags.json --file-list /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/syscalls_file_list.txt 
