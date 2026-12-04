#!/bin/sh
# Chạy từ thư mục gốc của dự án: ./test/run.sh
set -e
cd "$(dirname "$0")/.."
g++ -std=c++17 -Wall -Wextra -I test/stub -I controller/src test/test_controller.cpp -o test/.test_bin
./test/.test_bin
g++ -std=c++17 -Wall -Wextra -I controller/src test/test_sensor_link.cpp -o test/.test_sensor_link_bin
./test/.test_sensor_link_bin
g++ -std=c++17 -Wall -Wextra -I test/stub -I controller/src test/test_room_adjust.cpp -o test/.test_room_adjust_bin
./test/.test_room_adjust_bin
