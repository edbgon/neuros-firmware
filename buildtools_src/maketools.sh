#! /bin/bash
########################################################################################
#			            maketools.sh
# Quick script to build the neuros firmware buildtools on linux with gcc.
# Instructions for its use (and use of the tools) is in the HOWTO at 
# http://nerochiaro.net/code/neuros/build_on_linux.htm
# 
# - 1.0 2005-08-22 
#     + first release
########################################################################################
#! /bin/bash

echo "[ Cleaning up old versions ]"

rm bootversion/bootversion
rm hexmerger/hexmerger
rm emuflash/emuflash

echo "[ Building bootversion ]"

cd bootversion
gcc main.c -o bootversion
cd ..

echo "[ Building emuflash ]"

cd emuflash
gcc main.c -o emuflash
cd ..

echo "[ Building hexmerger ]"

cd hexmerger
gcc main.c -o hexmerger
cd ..

if [ -e "$1" ]; then
	echo "[ Copying tools into the source tree ]"
	cp -v bootversion/bootversion $1/ccs_projects/buildtools
	cp -v emuflash/emuflash $1/ccs_projects/buildtools
	cp -v hexmerger/hexmerger $1/ccs_projects/buildtools
else
	echo "Please manually copy the tools into the source tree or run again this script passing as argument the path to the root of your Neuros source tree (the dir that *contains* a subdir named 'source'."
fi

