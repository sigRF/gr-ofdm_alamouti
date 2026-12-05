/* -*- c++ -*- */
/*
 * Copyright 2017 Nikos Karamolegkos.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_ALAMOUTI_ALAMOUTI_TX_IMPL_H
#define INCLUDED_OFDM_ALAMOUTI_ALAMOUTI_TX_IMPL_H

#include <gnuradio/ofdm_alamouti/Alamouti_TX.h>
#include <atomic>
#include <vector>

namespace gr {
namespace ofdm_alamouti {

class Alamouti_TX_impl : public Alamouti_TX
{
private:
    const size_t d_N_data_subc;
    const size_t d_N_preamble_subc;
    const size_t d_channel_len;

    // One burst per antenna: [preamble+CP | alamouti+CP | zeros of equal length]
    std::vector<gr_complex> d_tx1_burst;
    std::vector<gr_complex> d_tx2_burst;

    // Number of bursts requested via "tx_en" and not yet started
    std::atomic<size_t> d_pending{ 0 };
    // Position inside the burst currently being transmitted (0 = idle)
    size_t d_offset = 0;

    void handle_tx_en(const pmt::pmt_t& msg);

    static void create_data(gr_complex* random_symbols,
                            int random_factor,
                            int step,
                            size_t n_items);

    static std::vector<gr_complex> ifft_with_cp(const std::vector<gr_complex>& freq,
                                                size_t cp_len);

public:
    Alamouti_TX_impl(size_t N_data_subc, size_t N_preamble_subc, size_t channel_len);
    ~Alamouti_TX_impl() override;

    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items) override;
};

} // namespace ofdm_alamouti
} // namespace gr

#endif /* INCLUDED_OFDM_ALAMOUTI_ALAMOUTI_TX_IMPL_H */
