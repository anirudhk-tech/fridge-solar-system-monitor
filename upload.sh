set -e
arduino-cli compile --fqbn m5stack:esp32:m5stack_cardputer .
arduino-cli upload -p /dev/cu.usbmodem101 --fqbn m5stack:esp32:m5stack_cardputer .
