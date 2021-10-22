set SBL_KEY_DIR=Keys
python BuildLoader.py build tgl -p "OsLoader.efi:LLDR:Lz4;UefiPld.fd:UEFI:Lzma" -r
python Platform/TigerlakeBoardPkg/Script/StitchLoader.py -i BVTLR011.bin -s Outputs/tgl/SlimBootloader.bin -o sbl_tgl_Cg_TCTL.bin
