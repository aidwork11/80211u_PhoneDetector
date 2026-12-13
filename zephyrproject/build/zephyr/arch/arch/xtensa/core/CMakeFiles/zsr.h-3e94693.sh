set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/arch/arch/xtensa/core
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/arch/xtensa/core/gen_zsr.py     /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/core-isa-dM.h /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/zsr.h
