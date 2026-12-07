gcc -std=c11 -Wall -Wextra -Wpedantic -O2 common.c controller.c -o controller.exe -lws2_32
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 common.c receiver.c -o receiver.exe -lws2_32