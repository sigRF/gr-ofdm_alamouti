/* -*- c++ -*- */
/*
 * Copyright 2017 Nikos Karamolegkos.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_ALAMOUTI_ALAMOUTI_TX_H
#define INCLUDED_OFDM_ALAMOUTI_ALAMOUTI_TX_H

#include <gnuradio/ofdm_alamouti/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace ofdm_alamouti {

/*!
 * \brief Two-antenna Alamouti STC transmitter using OFDM.
 * \ingroup ofdm_alamouti
 *
 * \details
 * Builds one packet per antenna: a cyclic-prefixed OFDM preamble followed by
 * a cyclic-prefixed, Alamouti-coded OFDM data symbol. The packet is followed
 * by the same number of zero samples.
 *
 * Each message received on the "tx_en" port emits one packet + zeros burst
 * on both outputs. The message content is ignored. While no message is
 * pending, the block produces nothing.
 */
class OFDM_ALAMOUTI_API Alamouti_TX : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<Alamouti_TX> sptr;

    /*!
     * \param N_data_subc Number of data subcarriers (must be even).
     * \param N_preamble_subc Number of preamble subcarriers.
     * \param channel_len Cyclic prefix length (max channel taps).
     */
    static sptr make(size_t N_data_subc, size_t N_preamble_subc, size_t channel_len);
};

} // namespace ofdm_alamouti
} // namespace gr

#endif /* INCLUDED_OFDM_ALAMOUTI_ALAMOUTI_TX_H */
