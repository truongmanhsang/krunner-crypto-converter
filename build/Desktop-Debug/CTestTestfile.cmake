# CMake generated Testfile for 
# Source directory: /mnt/DATA-2/Projects/cryptorunner
# Build directory: /mnt/DATA-2/Projects/cryptorunner/build/Desktop-Debug
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(appstreamtest "/usr/bin/cmake" "-DAPPSTREAMCLI=/usr/bin/appstreamcli" "-DINSTALL_FILES=/mnt/DATA-2/Projects/cryptorunner/build/Desktop-Debug/install_manifest.txt" "-P" "/usr/share/ECM/kde-modules/appstreamtest.cmake")
set_tests_properties(appstreamtest PROPERTIES  _BACKTRACE_TRIPLES "/usr/share/ECM/kde-modules/KDECMakeSettings.cmake;168;add_test;/usr/share/ECM/kde-modules/KDECMakeSettings.cmake;187;appstreamtest;/usr/share/ECM/kde-modules/KDECMakeSettings.cmake;0;;/mnt/DATA-2/Projects/cryptorunner/CMakeLists.txt;15;include;/mnt/DATA-2/Projects/cryptorunner/CMakeLists.txt;0;")
