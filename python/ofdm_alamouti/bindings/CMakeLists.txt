# Copyright 2020 Free Software Foundation, Inc.
#
# This file is part of GNU Radio
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

########################################################################
# Check if there is C++ code at all
########################################################################
if(NOT ofdm_alamouti_sources)
    message(STATUS "No C++ sources... skipping python bindings")
    return()
endif(NOT ofdm_alamouti_sources)

########################################################################
# Check for pygccxml
########################################################################
gr_python_check_module_raw("pygccxml" "import pygccxml" PYGCCXML_FOUND)

include(GrPybind)

########################################################################
# Python Bindings
########################################################################

list(APPEND ofdm_alamouti_python_files
    Alamouti_TX_python.cc python_bindings.cc)

gr_pybind_make_oot(ofdm_alamouti ../../.. gr::ofdm_alamouti "${ofdm_alamouti_python_files}")

# copy bindings extension for use in QA test module
add_custom_command(
    TARGET ofdm_alamouti_python
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:ofdm_alamouti_python>
            ${PROJECT_BINARY_DIR}/test_modules/gnuradio/ofdm_alamouti/)

install(
    TARGETS ofdm_alamouti_python
    DESTINATION ${GR_PYTHON_DIR}/gnuradio/ofdm_alamouti
    COMPONENT pythonapi)
