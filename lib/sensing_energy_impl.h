/* -*- c++ -*- */
/*
 * Copyright 2017 gr-spy authors.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_SPY_SENSING_ENERGY_IMPL_H
#define INCLUDED_SPY_SENSING_ENERGY_IMPL_H

#include "sensing_mode.h"
#include <gnuradio/fft/fft.h>
#include <gnuradio/spy/sensing_energy.h>
#include <volk/volk_alloc.hh>

namespace gr {
namespace spy {

class sensing_energy_impl : public sensing_energy
{
private:
    const size_t d_fft_size;
    const size_t d_num_channels;
    const size_t d_subs_per_channel;
    const double d_samp_rate;
    const bool d_nf_est;
    const float d_occup_percent;
    const float d_noise_floor;
    const double d_sec_per_fft;
    const float d_threshold;

    size_t d_fft_queue;
    size_t d_fft_cnt;
    size_t d_cycles_nf_left;
    sensing_mode d_mode;

    fft::fft_complex_fwd d_fft;

    volk::vector<gr_complex> d_fftshift;
    volk::vector<float> d_psd;
    volk::vector<float> d_flat_top_win;
    volk::vector<float> d_noise_floor_vec_db;
    volk::vector<float> d_channel_stats;

    const pmt::pmt_t d_out_port;

    void sense_and_decide(const gr_complex* in);
    void refresh_nf(const gr_complex* in);
    void message_print(const float* vector, size_t vector_size);
    void set_nf(float val);
    void calculate_psd(const gr_complex* in);
    void add_to_nf(float val);

public:
    sensing_energy_impl(size_t fft_size,
                        double samp_rate,
                        bool nf_est,
                        float noise_floor,
                        int num_channels,
                        float threshold,
                        uint8_t occup_percent);
    ~sensing_energy_impl() override;

    // Where all the action really happens
    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items) override;
};

} // namespace spy
} // namespace gr

#endif /* INCLUDED_SPY_SENSING_ENERGY_IMPL_H */
