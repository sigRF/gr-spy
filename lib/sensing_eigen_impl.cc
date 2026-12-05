/* -*- c++ -*- */
/*
 * Copyright 2017 gr-spy authors.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "sensing_eigen_impl.h"
#include <gnuradio/io_signature.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace gr {
namespace spy {

sensing_eigen::sptr
sensing_eigen::make(size_t fft_size, double samp_rate, bool nf_est, float noise_floor)
{
    return gnuradio::make_block_sptr<sensing_eigen_impl>(
        fft_size, samp_rate, nf_est, noise_floor);
}

/*
 * The private constructor
 */
sensing_eigen_impl::sensing_eigen_impl(size_t fft_size,
                                       double samp_rate,
                                       bool nf_est,
                                       float noise_floor)
    : gr::sync_block("sensing_eigen",
                     gr::io_signature::make(1, 1, sizeof(gr_complex)),
                     gr::io_signature::make(0, 0, 0)),
      d_fft_size(fft_size),
      d_samp_rate(samp_rate),
      d_fft_queue(0),
      d_fft_cnt(0),
      d_cycles_nf_left(0),
      d_mode(nf_est ? sensing_mode::NOISE_FLOOR_ESTIMATION
                    : sensing_mode::SPECTRUM_SENSING)
{
    if (fft_size == 0) {
        throw std::invalid_argument("sensing_eigen: fft_size must be > 0");
    }
    if (samp_rate <= 0) {
        throw std::invalid_argument("sensing_eigen: samp_rate must be positive");
    }
    d_cycles_nf_left = static_cast<size_t>(
        std::max(0.0, std::floor(0.1 / (d_fft_size / d_samp_rate))));

    set_output_multiple(d_fft_size);
    message_port_register_out(pmt::mp("out"));
}

/*
 * Our virtual destructor.
 */
sensing_eigen_impl::~sensing_eigen_impl() {}

int sensing_eigen_impl::work(int noutput_items,
                             gr_vector_const_void_star& input_items,
                             gr_vector_void_star& output_items)
{
    d_fft_queue = noutput_items / d_fft_size;
    d_fft_cnt = 0;

    switch (d_mode) {
    case sensing_mode::NOISE_FLOOR_ESTIMATION:
        while (d_fft_cnt < d_fft_queue) {
            if (d_cycles_nf_left > 0) {
                d_cycles_nf_left--;
                d_fft_cnt++;
            } else {
                d_mode = sensing_mode::SPECTRUM_SENSING;
                break;
            }
        }
        break;

    case sensing_mode::SPECTRUM_SENSING:
        while (d_fft_cnt < d_fft_queue) {
            d_fft_cnt++;
        }
        break;
    }
    return noutput_items;
}

} /* namespace spy */
} /* namespace gr */
