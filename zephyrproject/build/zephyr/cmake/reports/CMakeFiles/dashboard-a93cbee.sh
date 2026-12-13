set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/cmake/reports
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/dashboard/dashboard.py --output /Users/aidanworkman/Documents/RasPi/zephyrproject/build/dashboard --zephyr-base /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr --kernel-bin-name zephyr --open /Users/aidanworkman/Documents/RasPi/zephyrproject/build
