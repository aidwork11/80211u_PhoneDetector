set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/footprint/size_report -k /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/zephyr.elf -z /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr -o /Users/aidanworkman/Documents/RasPi/zephyrproject/build --workspace=/Users/aidanworkman/Documents/RasPi/zephyrproject -d 99 --json ram.json ram
