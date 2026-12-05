find_package(PkgConfig)

PKG_CHECK_MODULES(PC_GR_SPY gnuradio-spy)

FIND_PATH(
    GR_SPY_INCLUDE_DIRS
    NAMES gnuradio/spy/api.h
    HINTS $ENV{SPY_DIR}/include
        ${PC_SPY_INCLUDEDIR}
    PATHS ${CMAKE_INSTALL_PREFIX}/include
          /usr/local/include
          /usr/include
)

FIND_LIBRARY(
    GR_SPY_LIBRARIES
    NAMES gnuradio-spy
    HINTS $ENV{SPY_DIR}/lib
        ${PC_SPY_LIBDIR}
    PATHS ${CMAKE_INSTALL_PREFIX}/lib
          ${CMAKE_INSTALL_PREFIX}/lib64
          /usr/local/lib
          /usr/local/lib64
          /usr/lib
          /usr/lib64
          )

include("${CMAKE_CURRENT_LIST_DIR}/gnuradio-spyTarget.cmake")

INCLUDE(FindPackageHandleStandardArgs)
FIND_PACKAGE_HANDLE_STANDARD_ARGS(GR_SPY DEFAULT_MSG GR_SPY_LIBRARIES GR_SPY_INCLUDE_DIRS)
MARK_AS_ADVANCED(GR_SPY_LIBRARIES GR_SPY_INCLUDE_DIRS)
