set SBL_KEY_DIR=Keys
python BuildLoader.py build tgl  -r
python Platform/TigerlakeBoardPkg/Script/StitchLoader.py -i _me_halted_notxt_50MHz_BVTOR424_rafael.bin -s Outputs/tgl/SlimBootloader.bin -o sbl_tgl_Cg_TCTO.bin
