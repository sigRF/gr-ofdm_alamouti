/* -*- c++ -*- */
/*
 * Copyright 2017 Nikos Karamolegkos.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "Alamouti_TX_impl.h"
#include <gnuradio/fft/fft.h>
#include <gnuradio/io_signature.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace gr {
namespace ofdm_alamouti {

Alamouti_TX::sptr
Alamouti_TX::make(size_t N_data_subc, size_t N_preamble_subc, size_t channel_len)
{
    return gnuradio::make_block_sptr<Alamouti_TX_impl>(
        N_data_subc, N_preamble_subc, channel_len);
}

Alamouti_TX_impl::Alamouti_TX_impl(size_t N_data_subc,
                                   size_t N_preamble_subc,
                                   size_t channel_len)
    : gr::sync_block("Alamouti_TX",
                     gr::io_signature::make(0, 0, 0),
                     gr::io_signature::make(2, 2, sizeof(gr_complex))),
      d_N_data_subc(N_data_subc),
      d_N_preamble_subc(N_preamble_subc),
      d_channel_len(channel_len)
{
    if (d_N_data_subc == 0 || d_N_data_subc % 2 != 0) {
        throw std::invalid_argument(
            "Alamouti_TX: N_data_subc must be a positive even number");
    }
    if (d_N_preamble_subc == 0) {
        throw std::invalid_argument("Alamouti_TX: N_preamble_subc must be positive");
    }
    if (d_channel_len > d_N_data_subc || d_channel_len > d_N_preamble_subc) {
        throw std::invalid_argument(
            "Alamouti_TX: channel_len must not exceed N_data_subc or N_preamble_subc");
    }

    // Random preamble on even subcarriers (odd ones stay zero), scaled by sqrt(2)
    std::vector<gr_complex> PREAMBLE(d_N_preamble_subc, gr_complex(0, 0));
    create_data(PREAMBLE.data(), 1, 2, d_N_preamble_subc);
    for (auto& s : PREAMBLE) {
        s *= std::sqrt(2.0f);
    }

    // Random data on every subcarrier
    std::vector<gr_complex> DATA(d_N_data_subc);
    create_data(DATA.data(), 2, 1, d_N_data_subc);

    // Alamouti coding across adjacent subcarrier pairs
    std::vector<gr_complex> ALAMOUTI1(d_N_data_subc);
    std::vector<gr_complex> ALAMOUTI2(d_N_data_subc);
    for (size_t i = 0; i < d_N_data_subc; i += 2) {
        /* first slot */
        ALAMOUTI1[i] = DATA[i];
        ALAMOUTI2[i] = DATA[i + 1];
        /* second slot */
        ALAMOUTI1[i + 1] = -std::conj(DATA[i + 1]);
        ALAMOUTI2[i + 1] = std::conj(DATA[i]);
    }

    const auto preambleCP = ifft_with_cp(PREAMBLE, d_channel_len);
    const auto alamouti1CP = ifft_with_cp(ALAMOUTI1, d_channel_len);
    const auto alamouti2CP = ifft_with_cp(ALAMOUTI2, d_channel_len);

    // Packet per antenna (same preamble on both), followed by an equal run of zeros
    const size_t packet_len = preambleCP.size() + alamouti1CP.size();
    d_tx1_burst.assign(2 * packet_len, gr_complex(0, 0));
    d_tx2_burst.assign(2 * packet_len, gr_complex(0, 0));

    auto it1 = std::copy(preambleCP.begin(), preambleCP.end(), d_tx1_burst.begin());
    std::copy(alamouti1CP.begin(), alamouti1CP.end(), it1);
    auto it2 = std::copy(preambleCP.begin(), preambleCP.end(), d_tx2_burst.begin());
    std::copy(alamouti2CP.begin(), alamouti2CP.end(), it2);

    message_port_register_in(pmt::mp("tx_en"));
    set_msg_handler(pmt::mp("tx_en"),
                    [this](const pmt::pmt_t& msg) { this->handle_tx_en(msg); });
}

Alamouti_TX_impl::~Alamouti_TX_impl() {}

void Alamouti_TX_impl::handle_tx_en(const pmt::pmt_t& /*msg*/) { d_pending++; }

std::vector<gr_complex> Alamouti_TX_impl::ifft_with_cp(const std::vector<gr_complex>& freq,
                                                       size_t cp_len)
{
    const size_t n = freq.size();
    fft::fft_complex_rev ifft(n, 1);
    std::copy(freq.begin(), freq.end(), ifft.get_inbuf());
    ifft.execute();
    const gr_complex* time = ifft.get_outbuf();

    // Unnormalized IFFT scaled by sqrt(N)/N = 1/sqrt(N)
    const float scale = 1.0f / std::sqrt(static_cast<float>(n));

    std::vector<gr_complex> out(n + cp_len);
    for (size_t i = 0; i < cp_len; i++) {
        out[i] = time[n - cp_len + i] * scale;
    }
    for (size_t i = 0; i < n; i++) {
        out[cp_len + i] = time[i] * scale;
    }
    return out;
}

int Alamouti_TX_impl::work(int noutput_items,
                           gr_vector_const_void_star& input_items,
                           gr_vector_void_star& output_items)
{
    auto out1 = static_cast<gr_complex*>(output_items[0]);
    auto out2 = static_cast<gr_complex*>(output_items[1]);

    const size_t burst_len = d_tx1_burst.size();
    size_t produced = 0;

    while (produced < static_cast<size_t>(noutput_items)) {
        if (d_offset == 0) {
            if (d_pending == 0) {
                break; // idle: the scheduler wakes us when a message arrives
            }
            d_pending--;
        }
        const size_t n =
            std::min(burst_len - d_offset, static_cast<size_t>(noutput_items) - produced);
        std::memcpy(out1 + produced, &d_tx1_burst[d_offset], n * sizeof(gr_complex));
        std::memcpy(out2 + produced, &d_tx2_burst[d_offset], n * sizeof(gr_complex));
        produced += n;
        d_offset = (d_offset + n) % burst_len;
    }

    return static_cast<int>(produced);
}

void Alamouti_TX_impl::create_data(gr_complex* random_symbols,
                                   int random_factor,
                                   int step,
                                   size_t n_items)
{
    // Deterministic QPSK (+-1 +-1j) symbols so the receiver can regenerate them
    for (size_t i = 0; i < n_items; i += step) {
        srand(static_cast<unsigned>(i * random_factor));
        random_symbols[i].real(1 - 2 * (rand() % 2));
        random_symbols[i].imag(1 - 2 * (rand() % 2));
    }
}

} /* namespace ofdm_alamouti */
} /* namespace gr */
