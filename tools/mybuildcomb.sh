set -e

echo "create combined.img"
./device/generic/goldfish/tools/mk_combined_img.py -i myconfig.txt
echo  "move it to system-qemu.img" 
mv out/target/product/generic_x86_64/combined.img out/target/product/generic_x86_64/system-qemu.img
echo "create userdata-qemu.img"
device/generic/goldfish/tools/mk_qemu_image.sh out/target/product/generic_x86_64/userdata.img
echo "remove userdata-qemu.img.qcow2"
rm -rf out/target/product/generic_x86_64/userdata.img.qcow2
echo "remove VerifiedBootParams.textproto"
rm -rf out/target/product/generic_x86_64/VerifiedBootParams.textproto
cp -f advancedFeatures.ini out/target/product/generic_x86_64/
