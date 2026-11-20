#!/bin/sh
# The i386 scout image's GNU as 2.22 (retail's relaxation), run from the amd64 image via its own loader.
exec /i386as/lib/ld-linux.so.2 --library-path /i386as/lib /i386as/as.bin "$@"
