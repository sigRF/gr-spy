/* -*- c++ -*- */
/*
 * Copyright 2017 gr-spy authors.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_SPY_SENSING_EIGEN_IMPL_H
#define INCLUDED_SPY_SENSING_EIGEN_IMPL_H

#include "sensing_mode.h"
#include <gnuradio/spy/sensing_eigen.h>

namespace gr {
namespace spy {

class sensing_eigen_impl : public sensing_eigen
{
private:
    const size_t d_fft_size;
    const double d_samp_rate;

    size_t d_fft_queue;
    size_t d_fft_cnt;
    size_t d_cycles_nf_left;

    sensing_mode d_mode;

public:
    sensing_eigen_impl(size_t fft_size, double samp_rate, bool nf_est, float noise_floor);
    ~sensing_eigen_impl() override;

    // Where all the action really happens
    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items) override;
};

} // namespace spy
} // namespace gr

#endif /* INCLUDED_SPY_SENSING_EIGEN_IMPL_H */
