cmake_minimum_required(VERSION 3.16)

project(krunner-crypto-converter)

set(QT_MIN_VERSION "6.6.0")
set(KF_MIN_VERSION "6.0.0")

set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g")

find_package(ECM ${KF_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)

find_package(Qt6 ${QT_MIN_VERSION} CONFIG REQUIRED COMPONENTS
    Core
    Network
)

find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS
    Runner
    I18n
)

add_library(krunner_cryptoconverter MODULE cryptorunner.cpp)

target_link_libraries(krunner_cryptoconverter
    Qt6::Core
    Qt6::Network
    KF6::Runner
    KF6::I18n
)

#install(TARGETS krunner_cryptoconverter DESTINATION ${KDE_INSTALL_PLUGINDIR}/kf6/krunner)
install(TARGETS krunner_cryptoconverter DESTINATION ${KDE_INSTALL_QTPLUGINDIR}/kf6/krunner)


