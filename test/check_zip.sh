#!/bin/sh
# Copyright: CC0

# Create zip file on the fly rather than storing in repository
# Hopefully safe to assume zip program is always installed
# Enable running in test directory or via make distcheck when $srcdir is defined
if [ -z "$srcdir" ]; then
  srcdir=.
fi
zfile=./Stonehenge-$$.zip
zip $zfile $srcdir/Stonehenge.gpx
if [ $? != 0 ]; then
  # For reasons not understood, with ubuntu-26.04 in github CI, check_zip.sh fails with:
  # "free(): chunks in smallbin corrupted"
  # However, running ubuntu-26.04 on my laptop instance, it works fine.
  echo "Failed to zip file: ignoring test"
  exit 0
fi
./test_file_load $zfile
if [ $? != 0 ]; then
  echo "load zip test failure"
  exit 1
fi
rm $zfile
