#!/usr/bin/env python
#
# Copyright 2017 gr-spy authors.
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

import time

import numpy as np
import pmt
from gnuradio import blocks, gr, gr_unittest

try:
    from gnuradio.spy import sensing_eigen, sensing_energy
except ImportError:
    import os
    import sys
    dirname, filename = os.path.split(os.path.abspath(__file__))
    sys.path.append(os.path.join(dirname, "bindings"))
    from gnuradio.spy import sensing_eigen, sensing_energy


class qa_sensing_energy(gr_unittest.TestCase):

    def setUp(self):
        self.tb = gr.top_block()

    def tearDown(self):
        self.tb = None

    def run_energy(self, data, **kwargs):
        args = dict(fft_size=64, samp_rate=1e6, nf_est=False, noise_floor=-30.0,
                    num_channels=4, threshold=10.0, occup_percent=20)
        args.update(kwargs)
        src = blocks.vector_source_c(data, False)
        dut = sensing_energy(**args)
        dbg = blocks.message_debug()
        self.tb.connect(src, dut)
        self.tb.msg_connect(dut, "out", dbg, "store")
        self.tb.run()
        # let the message queue drain
        time.sleep(0.1)
        return [pmt.f32vector_elements(dbg.get_message(i))
                for i in range(dbg.num_messages())]

    def test_instance(self):
        sensing_energy(1024, 1e6, False, -100.0, 8, 10.0, 20)
        sensing_eigen(1024, 1e6, False, -100.0)

    def test_invalid_args(self):
        with self.assertRaises(ValueError):
            sensing_energy(63, 1e6, False, -100.0, 4, 10.0, 20)
        with self.assertRaises(ValueError):
            sensing_energy(64, 1e6, False, -100.0, 0, 10.0, 20)

    def test_tone_occupies_one_channel(self):
        fft_size, n_fft = 64, 10
        n = np.arange(fft_size * n_fft)
        # tone at +fs/8 -> after fftshift it lands in bin 40, i.e. channel 2 of 4
        tone = np.exp(2j * np.pi * (8 / fft_size) * n).astype(np.complex64)
        msgs = self.run_energy(tone.tolist(), fft_size=fft_size)
        self.assertEqual(len(msgs), n_fft)
        for m in msgs:
            self.assertEqual(len(m), 4)
            self.assertEqual(list(m), [0.0, 0.0, 1.0, 0.0])

    def test_silence_is_free(self):
        msgs = self.run_energy([1e-6 + 0j] * (64 * 5))
        self.assertEqual(len(msgs), 5)
        for m in msgs:
            self.assertEqual(list(m), [0.0] * 4)

    def test_noise_floor_estimation(self):
        # 100 ms at 64 kS/s with fft 64 -> 100 estimation FFTs, no messages
        fs, fft_size = 64000, 64
        rng = np.random.default_rng(0)
        noise = (rng.standard_normal(fft_size * 100) +
                 1j * rng.standard_normal(fft_size * 100)).astype(np.complex64) * 0.01
        msgs = self.run_energy(noise.tolist(), fft_size=fft_size, samp_rate=fs,
                               nf_est=True)
        self.assertEqual(len(msgs), 0)


if __name__ == '__main__':
    gr_unittest.run(qa_sensing_energy)
