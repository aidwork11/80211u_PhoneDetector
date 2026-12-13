set -e

cd /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr
/Users/aidanworkman/Documents/RasPi/zephyrproject/.venv/bin/python3.13 /Users/aidanworkman/Documents/RasPi/zephyrproject/zephyr/scripts/build/gen_syscalls.py --json-file /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/misc/generated/syscalls.json --base-output include/generated/zephyr/syscalls --syscall-dispatch include/generated/zephyr/syscall_dispatch.c --syscall-exports-llext include/generated/zephyr/syscall_exports_llext.c --syscall-weakdefs-llext syscall_weakdefs_llext.c --syscall-list /Users/aidanworkman/Documents/RasPi/zephyrproject/build/zephyr/include/generated/zephyr/syscall_list.h  --split-type k_timeout_t --split-type k_ticks_t
