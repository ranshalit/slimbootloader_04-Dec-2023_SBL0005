set SBL_KEY_DIR=Keys
python BuildLoader.py build ehl  -r
python Platform/ElkhartlakeBoardPkg/Script/StitchLoader.py -i PA70R902.bin -s Outputs/tgl/SlimBootloader.bin -o sbl_ehl_pa70.bin
