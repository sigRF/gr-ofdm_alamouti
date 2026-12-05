#!/usr/bin/env python3
#
# Copyright 2017 Nikos Karamolegkos.
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

import time

import numpy as np
import pmt
from gnuradio import gr, gr_unittest, blocks

try:
    from gnuradio.ofdm_alamouti import Alamouti_TX
except ImportError:
    import os
    import sys
    dirname, filename = os.path.split(os.path.abspath(__file__))
    sys.path.append(os.path.join(dirname, "bindings"))
    from gnuradio.ofdm_alamouti import Alamouti_TX


def expected_bursts(n_data, n_pre, cp):
    """Reference model of the transmitted bursts, independent of the C++ code."""
    import ctypes
    libc = ctypes.CDLL(None)

    def create_data(n, factor, step):
        out = np.zeros(n, dtype=np.complex64)
        for i in range(0, n, step):
            libc.srand(i * factor)
            re = 1 - 2 * (libc.rand() % 2)
            im = 1 - 2 * (libc.rand() % 2)
            out[i] = re + 1j * im
        return out

    pre = create_data(n_pre, 1, 2) * np.sqrt(2)
    data = create_data(n_data, 2, 1)
    a1 = np.empty_like(data)
    a2 = np.empty_like(data)
    a1[0::2] = data[0::2]
    a2[0::2] = data[1::2]
    a1[1::2] = -np.conj(data[1::2])
    a2[1::2] = np.conj(data[0::2])

    def ofdm(x):
        t = np.fft.ifft(x) * len(x) / np.sqrt(len(x))  # unnormalized IFFT / sqrt(N)
        return np.concatenate([t[-cp:] if cp else t[:0], t])

    p = ofdm(pre)
    tx1 = np.concatenate([p, ofdm(a1)])
    tx2 = np.concatenate([p, ofdm(a2)])
    zeros = np.zeros(len(tx1), dtype=np.complex64)
    return np.concatenate([tx1, zeros]), np.concatenate([tx2, zeros])


class qa_Alamouti_TX(gr_unittest.TestCase):

    def setUp(self):
        self.tb = gr.top_block()

    def tearDown(self):
        self.tb = None

    def run_with_messages(self, n_data, n_pre, cp, n_msgs):
        tx = Alamouti_TX(n_data, n_pre, cp)
        burst_len = 2 * (n_data + n_pre + 2 * cp)
        head1 = blocks.head(gr.sizeof_gr_complex, n_msgs * burst_len)
        head2 = blocks.head(gr.sizeof_gr_complex, n_msgs * burst_len)
        snk1 = blocks.vector_sink_c()
        snk2 = blocks.vector_sink_c()
        self.tb.connect((tx, 0), head1, snk1)
        self.tb.connect((tx, 1), head2, snk2)

        self.tb.start()
        for _ in range(n_msgs):
            tx._post(pmt.intern("tx_en"), pmt.PMT_T)
        deadline = time.time() + 5
        while len(snk1.data()) < n_msgs * burst_len and time.time() < deadline:
            time.sleep(0.01)
        self.tb.stop()
        self.tb.wait()
        return np.array(snk1.data()), np.array(snk2.data())

    def test_001_one_burst_per_message(self):
        n_data, n_pre, cp = 64, 32, 4
        out1, out2 = self.run_with_messages(n_data, n_pre, cp, 3)
        exp1, exp2 = expected_bursts(n_data, n_pre, cp)
        self.assertEqual(len(out1), 3 * len(exp1))
        self.assertEqual(len(out2), 3 * len(exp2))
        np.testing.assert_allclose(out1, np.tile(exp1, 3), atol=1e-5)
        np.testing.assert_allclose(out2, np.tile(exp2, 3), atol=1e-5)

    def test_002_large_burst_split_across_work_calls(self):
        # Burst longer than the default output buffer, so work() must split it
        n_data, n_pre, cp = 8192, 8192, 16
        out1, out2 = self.run_with_messages(n_data, n_pre, cp, 1)
        exp1, exp2 = expected_bursts(n_data, n_pre, cp)
        np.testing.assert_allclose(out1, exp1, atol=1e-4)
        np.testing.assert_allclose(out2, exp2, atol=1e-4)


if __name__ == '__main__':
    gr_unittest.run(qa_Alamouti_TX)
