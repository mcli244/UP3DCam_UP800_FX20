## Make a copy of device-db in the user's HOME folder if it is not there already
if [ ! -e $HOME/.modustoolbox/global/device-db ]
then
    mkdir -p $HOME/.modustoolbox/global/device-db
    echo "Copying device-db to global folder"
    cp -r ../mtb_shared/device-db/* $HOME/.modustoolbox/global/device-db
    echo "Done"
else
    echo "device-db up to date."
fi
