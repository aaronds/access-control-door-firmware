#!/bin/bash
SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
docker run -it -v $SCRIPT_DIR:/workspace stklcode/avr-toolchain
