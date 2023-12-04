set SBL_KEY_DIR=Keys
REM python BuildLoader.py build tgl -p "OsLoader.efi:LLDR:Lz4;UefiPld_no_shell.fd:UEFI:Lzma" -r
python BuildLoader.py build tgl -p "OsLoader.efi:LLDR:Lz4;UefiPld_rfl_edk2-stable202008_SBL_TGL-UP3_MR8_release.fd:UEFI:Lzma" -r
python Platform/TigerlakeBoardPkg/Script/StitchLoader.py -i _me_halted_notxt_x4_50MHz_BVTOR908_rafael.bin -s Outputs/tgl/SlimBootloader.bin -o sbl_tgl_Cg_TCTO.bin
