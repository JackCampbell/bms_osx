#!/bin/bash
# Make a waf-built BlackMesaUI.dylib load from a stage: Homebrew Qt references -> @rpath, staged rpaths, ad hoc re-sign.
# usage: fixui.sh <in.dylib> <out.dylib>
set -e
cp "$1" "$2"
for fw in $(otool -L "$2" | awk '/\/opt\/homebrew\/opt\/qt@5\/lib\//{print $1}'); do
  install_name_tool -change "$fw" "@rpath/${fw#/opt/homebrew/opt/qt@5/lib/}" "$2" 2>/dev/null
done
install_name_tool -add_rpath @executable_path/bin/thirdparty/qt5/lib "$2" 2>/dev/null
install_name_tool -add_rpath @loader_path/thirdparty/qt5/lib "$2" 2>/dev/null
codesign --force --sign - "$2" 2>/dev/null
otool -L "$2" | grep -c '@rpath/Qt'
