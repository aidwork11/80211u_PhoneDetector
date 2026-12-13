set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/arch/arch/xtensa/core
/Users/aidanworkman/zephyr-sdk-1.0.1/gnu/xtensa-espressif_esp32_zephyr-elf/bin/xtensa-espressif_esp32_zephyr-elf-gcc -E -dM -U__XCC__ -I/Users/aidanworkman/Documents/RasPi/zephyrproject/modules/hal/espressif/components/xtensa/esp32/include -I/Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/soc/espressif /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/core-isa-dM.c -o /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/core-isa-dM.h
