find_package(PkgConfig)

PKG_CHECK_MODULES(PC_GR_OFDM_ALAMOUTI gnuradio-ofdm_alamouti)

FIND_PATH(
    GR_OFDM_ALAMOUTI_INCLUDE_DIRS
    NAMES gnuradio/ofdm_alamouti/api.h
    HINTS $ENV{OFDM_ALAMOUTI_DIR}/include
        ${PC_OFDM_ALAMOUTI_INCLUDEDIR}
    PATHS ${CMAKE_INSTALL_PREFIX}/include
          /usr/local/include
          /usr/include
)

FIND_LIBRARY(
    GR_OFDM_ALAMOUTI_LIBRARIES
    NAMES gnuradio-ofdm_alamouti
    HINTS $ENV{OFDM_ALAMOUTI_DIR}/lib
        ${PC_OFDM_ALAMOUTI_LIBDIR}
    PATHS ${CMAKE_INSTALL_PREFIX}/lib
          ${CMAKE_INSTALL_PREFIX}/lib64
          /usr/local/lib
          /usr/local/lib64
          /usr/lib
          /usr/lib64
          )

include("${CMAKE_CURRENT_LIST_DIR}/gnuradio-ofdm_alamoutiTarget.cmake")

INCLUDE(FindPackageHandleStandardArgs)
FIND_PACKAGE_HANDLE_STANDARD_ARGS(GR_OFDM_ALAMOUTI DEFAULT_MSG GR_OFDM_ALAMOUTI_LIBRARIES GR_OFDM_ALAMOUTI_INCLUDE_DIRS)
MARK_AS_ADVANCED(GR_OFDM_ALAMOUTI_LIBRARIES GR_OFDM_ALAMOUTI_INCLUDE_DIRS)
