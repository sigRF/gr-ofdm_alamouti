/* -*- c++ -*- */
/*
 * Copyright 2017 Nikos Karamolegkos.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <gnuradio/attributes.h>
#include <gnuradio/ofdm_alamouti/Alamouti_TX.h>
#include <boost/test/unit_test.hpp>
#include <stdexcept>

namespace gr {
namespace ofdm_alamouti {

BOOST_AUTO_TEST_CASE(test_Alamouti_TX_make)
{
    BOOST_CHECK_NO_THROW(Alamouti_TX::make(256, 256, 4));
    BOOST_CHECK_NO_THROW(Alamouti_TX::make(64, 128, 16));
}

BOOST_AUTO_TEST_CASE(test_Alamouti_TX_invalid_args)
{
    BOOST_CHECK_THROW(Alamouti_TX::make(255, 256, 4), std::invalid_argument);
    BOOST_CHECK_THROW(Alamouti_TX::make(0, 256, 4), std::invalid_argument);
    BOOST_CHECK_THROW(Alamouti_TX::make(256, 0, 4), std::invalid_argument);
    BOOST_CHECK_THROW(Alamouti_TX::make(8, 256, 16), std::invalid_argument);
}

} /* namespace ofdm_alamouti */
} /* namespace gr */
