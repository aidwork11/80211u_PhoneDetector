set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/gen_kobject_list.py --validation-output /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/driver-validation.h --include-subsystem-list /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/struct_tags.json 
