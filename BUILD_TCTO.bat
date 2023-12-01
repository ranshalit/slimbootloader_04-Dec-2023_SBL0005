set SBL_KEY_DIR=Keys
python BuildLoader.py build tgl  -r
python Platform/TigerlakeBoardPkg/Script/StitchLoader.py -i _me_halted_notxt_x4_50MHz_BVTOR908_rafael.bin -s Outputs/tgl/SlimBootloader.bin -o sbl_tgl_Cg_TCTO.bin


