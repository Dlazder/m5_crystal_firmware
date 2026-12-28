// All files from the functions/ folder

// system unsortable functions
#include "../functions/defaultLoop.h"
#include "../functions/mainMenuLoop.h"
#include "../functions/statusBarLoop.h"
#include "../functions/errorLoop.h"
// #include "../functions/lfsFilePickerLoop.h" // replaced by files/lfsFilePickerLoop.h


// Settings functions
#include "../functions/settings/settingsMenuLoop.h"
#include "../functions/settings/settingsClockLoop.h"
#include "../functions/settings/settingsStatusBarMenuLoop.h"
#include "../functions/settings/ssidLoop.h"
#include "../functions/settings/UIMenuLoop.h"
#include "../functions/settings/settingsMenuItemsLoop.h"
#include "../functions/settings/settingsSystemMenuLoop.h"


// Wi-Fi functions
#include "../functions/wifi/wifiApLoop.h"
#include "../functions/wifi/wifiScanLoop.h"
#include "../functions/wifi/lanScannerLoop.h"
#include "../functions/wifi/selectedLanScannerMenuLoop.h"
#include "../functions/wifi/lanScannerInfoLoop.h"
#include "../functions/wifi/lanScannerPortsLoop.h"
#include "../functions/wifi/lanScannerPortInfoLoop.h"
#include "../functions/wifi/lanScannerPortScanLoop.h"
#include "../functions/wifi/lanScannerDeauthLoop.h"
#include "../functions/wifi/wifiDeauthLoop.h"
#include "../functions/wifi/selectedWifiMenuLoop.h"
#include "../functions/wifi/wifiInfoLoop.h"
#include "../functions/wifi/wifiMenuLoop.h"
#include "../functions/wifi/wifiConnectLoop.h"
#include "../functions/wifi/weatherLoop.h"
#include "../functions/wifi/wifiDisconnectLoop.h"
#include "../functions/wifi/wifiBruteforceLoop.h"
#include "../functions/wifi/wifiBruteforceAllLoop.h"
#include "../functions/wifi/wifiDeauthAllLoop.h"
#include "../functions/wifi/evilPortalLoop.h"
#include "../functions/wifi/evilTwinLoop.h"
#include "../functions/wifi/webServerLoop.h"
#include "../functions/wifi/wifiHandshakeLoop.h"
#include "../functions/wifi/pcapToHashLoop.h"
#include "../functions/wifi/wifiPmkidLoop.h"
#include "../functions/wifi/wifiWpsPbcLoop.h"
#include "../functions/wifi/wifiChannelAnalyzerLoop.h"
#include "../functions/wifi/wifiCsiRadarLoop.h"
#include "../functions/wifi/wifiDeauthDetectorLoop.h"
#include "../functions/wifi/beacon/wifiBeaconSpamUtils.h"
#include "../functions/wifi/beacon/wifiBeaconSpamMenuLoop.h"
#include "../functions/wifi/beacon/wifiBeaconSpamRandomLoop.h"
#include "../functions/wifi/beacon/wifiBeaconSpamRickrollLoop.h"
#include "../functions/wifi/beacon/wifiBeaconSpamDictionaryLoop.h"
#include "../functions/wifi/lfsWebUILoop.h"


// Files
#include "../functions/files/filesMenuLoop.h"
#include "../functions/files/filePickerLFSLoop.h"
#include "../functions/files/filePickerSDLoop.h"
#include "../functions/files/selectedFileMenuLoop.h"
#include "../functions/files/deleteFileLoop.h"
#include "../functions/files/createFileLoop.h"
#include "../functions/files/fileOptionsLoop.h"
#include "../functions/files/createDirLoop.h"
#include "../functions/files/deleteDirLoop.h"
#include "../functions/files/folderInfoLoop.h"
#include "../functions/files/renameDirLoop.h"
#include "../functions/files/fileInfoLoop.h"
#include "../functions/files/renameFileLoop.h"
#include "../functions/files/readFileLoop.h"
#include "../functions/files/editFileLoop.h"
#include "../functions/files/copyFileLoop.h"
#include "../functions/files/pasteFileLoop.h"

// Bluetooth functions
#include "../functions/bluetooth/bluetoothMenuLoop.h"
#include "../functions/bluetooth/bluetoothMouseLoop.h"
#include "../functions/bluetooth/bluetoothShutterLoop.h"
#include "../functions/bluetooth/bluetoothPresenterLoop.h"
#include "../functions/bluetooth/bluetoothScanLoop.h"
#include "../functions/bluetooth/bluetoothKeyboardLoop.h"
#include "../functions/bluetooth/selectedBluetoothMenuLoop.h"
#include "../functions/bluetooth/bluetoothInfoLoop.h"
#include "../functions/bluetooth/bluetoothFinderLoop.h"
#include "../functions/bluetooth/bluetoothSnifferLoop.h"
#include "../functions/bluetooth/badBleLoop.h"
#include "../functions/bluetooth/bluetoothMouseJigglerLoop.h"
#include "../functions/bluetooth/led/bluetoothLedScanLoop.h"
#include "../functions/bluetooth/led/bluetoothLedColorLoop.h"
#include "../functions/bluetooth/led/selectedBluetoothLedLoop.h"
#include "../functions/bluetooth/beacon/bleSpamUtils.h"
#include "../functions/bluetooth/beacon/bleSpamMenuLoop.h"
#include "../functions/bluetooth/beacon/bleSpamRandomLoop.h"
#include "../functions/bluetooth/beacon/bleSpamRickrollLoop.h"
#include "../functions/bluetooth/beacon/bleSpamDictionaryLoop.h"
#include "../functions/bluetooth/beacon/bleSpamCustomLoop.h"


// NFC functions
#include "../functions/nfc/nfcMenuLoop.h"
#include "../functions/nfc/nfcReadLoop.h"
#include "../functions/nfc/nfcWriteLoop.h"
#include "../functions/nfc/nfcWriteUidLoop.h"
#include "../functions/nfc/nfcWriteSectorsLoop.h"
#include "../functions/nfc/nfcConfigurePinsMenuLoop.h"
#include "../functions/nfc/nfcPn532ConfigurePinsMenuLoop.h"
#include "../functions/nfc/nfcPn532ConfigureResetLoop.h"
#include "../functions/nfc/nfcRc522ConfigurePinsMenuLoop.h"
#include "../functions/nfc/nfcRc522ConfigureResetLoop.h"


// IR functions
#include "../functions/ir/irMenuLoop.h"
#include "../functions/ir/irReadLoop.h"
#include "../functions/ir/irSendLoop.h"
#include "../functions/ir/irTvBGoneLoop.h"
#include "../functions/ir/irConfigurePinsMenuLoop.h"
#include "../functions/ir/irConfigureResetLoop.h"


// RF / sub-GHz CC1101
#include "../functions/rf/rfMenuLoop.h"
#include "../functions/rf/rfRadioUtils.h"
#include "../functions/rf/cc1101SpectrumAnalyzerLoop.h"
#include "../functions/rf/cc1101RawSnifferLoop.h"
#include "../functions/rf/rfConfigurePinsMenuLoop.h"
#include "../functions/rf/rfConfigureResetLoop.h"

// NRF / 2.4 GHz nRF24L01
#include "../functions/nrf/nrfMenuLoop.h"
#include "../functions/nrf/nrfRadioUtils.h"
#include "../functions/nrf/nrfSpectrumAnalyzerLoop.h"
#include "../functions/nrf/nrfJammerLoop.h"
#include "../functions/nrf/nrfConfigurePinsMenuLoop.h"
#include "../functions/nrf/nrfConfigureResetLoop.h"

// UART
#include "../functions/uart/uartMenuLoop.h"
#include "../functions/uart/uartTerminalLoop.h"


// USB
#include "../functions/usb/usbMenuLoop.h"
#include "../functions/usb/badUsbLoop.h"
#include "../functions/usb/usbMouseJigglerLoop.h"
#include "../functions/usb/usbMouseLoop.h"
#include "../functions/usb/usbKeyboardLoop.h"
#include "../functions/usb/usbStorageLoop.h"


// Others
#include "../functions/other/otherMenuLoop.h"
#include "../functions/other/soundLevelLoop.h"
#include "../functions/other/levelToolLoop.h"
#include "../functions/other/clockLoop.h"
// Flashlight
#include "../functions/other/flashlight/flashLightMenuLoop.h"
#include "../functions/other/flashlight/flashLightLoop.h"
#include "../functions/other/flashlight/flashLightFlickerLoop.h"
// System
#include "../functions/other/system/systemInfoLoop.h"
#include "../functions/other/system/systemVersionLoop.h"
#include "../functions/other/system/systemMenuLoop.h"
#include "../functions/other/system/shutdownLoop.h"
