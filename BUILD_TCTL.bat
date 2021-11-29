set SBL_KEY_DIR=Keys
python BuildLoader.py build tgl  -r
python Platform/TigerlakeBoardPkg/Script/StitchLoader.py -i BVTLR011.bin -s Outputs/tgl/SlimBootloader.bin -o sbl_tgl_Cg_TCTL.bin
