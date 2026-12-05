# Copyright 2020 Free Software Foundation, Inc.
#
# This file is part of GNU Radio
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

########################################################################
# Check if there is C++ code at all
########################################################################
if(NOT spy_sources)
    message(STATUS "No C++ sources... skipping python bindings")
    return()
endif(NOT spy_sources)

########################################################################
# Check for pygccxml
########################################################################
gr_python_check_module_raw("pygccxml" "import pygccxml" PYGCCXML_FOUND)

include(GrPybind)

########################################################################
# Python Bindings
########################################################################

list(APPEND spy_python_files
    sensing_energy_python.cc
    sensing_eigen_python.cc python_bindings.cc)

gr_pybind_make_oot(spy ../../.. gr::spy "${spy_python_files}")

# copy bindings extension for use in QA test module
add_custom_command(
    TARGET spy_python
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:spy_python>
            ${PROJECT_BINARY_DIR}/test_modules/gnuradio/spy/)

install(
    TARGETS spy_python
    DESTINATION ${GR_PYTHON_DIR}/gnuradio/spy
    COMPONENT pythonapi)
