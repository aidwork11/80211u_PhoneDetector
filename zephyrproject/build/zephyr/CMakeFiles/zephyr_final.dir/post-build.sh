set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/opt/homebrew/bin/cmake -E echo Generating\ files\ from\ /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/zephyr.elf\ for\ board:\ esp32_devkitc/esp32/procpu
/opt/homebrew/bin/cmake -E copy zephyr_final.map zephyr.map
/Users/aidanworkman/zephyr-sdk-1.0.1/gnu/xtensa-espressif_esp32_zephyr-elf/bin/xtensa-espressif_esp32_zephyr-elf-objcopy --gap-fill 0xFF --output-target=binary --remove-section=.comment --remove-section=COMMON zephyr.elf zephyr.bin
/Users/aidanworkman/zephyr-sdk-1.0.1/gnu/xtensa-espressif_esp32_zephyr-elf/bin/xtensa-espressif_esp32_zephyr-elf-readelf -e zephyr.elf > zephyr.stat
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/check_init_priorities.py --elf-file=/Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/zephyr.elf
esptool --chip esp32 elf2image --ram-only-header --flash-mode dio --flash-freq 40m --flash-size 4MB -o /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/zephyr.bin /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/zephyr.elf
