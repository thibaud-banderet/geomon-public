#!/bin/bash

echo "Preparing the generic image"
./RootStock-NG.sh -c configs/geomon.conf

cd deploy/geomon

echo "Setting up a connected sd card at /dev/sdb"
./setup_sdcard.sh --mmc /dev/sdb --dtb beaglebone --enable-uboot-disable-pru

echo "Creating a 2gb .img file of the same image"
./setup_sdcard.sh --img-2gb geomon.img --dtb beaglebone --enable-uboot-disable-pru

cd ..
cd ..

echo "Cleaning up"
rm -rf ignore/*
rm -rf git
