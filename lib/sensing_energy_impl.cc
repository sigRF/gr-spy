/* -*- c++ -*- */
/*
 * Copyright 2017 gr-spy authors.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "sensing_energy_impl.h"
#include <gnuradio/io_signature.h>
#include <volk/volk.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace gr {
namespace spy {

sensing_energy::sptr sensing_energy::make(size_t fft_size,
                                          double samp_rate,
                                          bool nf_est,
                                          float noise_floor,
                                          int num_channels,
                                          float threshold,
                                          uint8_t occup_percent)
{
    return gnuradio::make_block_sptr<sensing_energy_impl>(
        fft_size, samp_rate, nf_est, noise_floor, num_channels, threshold, occup_percent);
}

/*
 * The private constructor
 */
sensing_energy_impl::sensing_energy_impl(size_t fft_size,
                                         double samp_rate,
                                         bool nf_est,
                                         float noise_floor,
                                         int num_channels,
                                         float threshold,
                                         uint8_t occup_percent)
    : gr::sync_block("sensing_energy",
                     gr::io_signature::make(1, 1, sizeof(gr_complex)),
                     gr::io_signature::make(0, 0, 0)),
      d_fft_size(fft_size),
      d_num_channels(num_channels > 0 ? num_channels : 1),
      d_subs_per_channel(d_fft_size / d_num_channels),
      d_samp_rate(samp_rate),
      d_nf_est(nf_est),
      d_occup_percent(occup_percent * 0.01f),
      d_noise_floor(noise_floor),
      d_sec_per_fft(d_fft_size / d_samp_rate),
      d_threshold(threshold),
      d_fft_queue(0),
      d_fft_cnt(0),
      d_cycles_nf_left(static_cast<size_t>(std::max(0.0, std::floor(0.1 / d_sec_per_fft)))),
      d_mode(sensing_mode::SPECTRUM_SENSING),
      d_fft(d_fft_size, 1),
      d_fftshift(d_fft_size),
      d_psd(d_fft_size),
      d_flat_top_win(d_fft_size),
      d_noise_floor_vec_db(d_fft_size, -400.0f),
      d_channel_stats(d_num_channels),
      d_out_port(pmt::mp("out"))
{
    if (fft_size < 2 || (fft_size % 2) != 0) {
        throw std::invalid_argument("sensing_energy: fft_size must be even and >= 2");
    }
    if (num_channels <= 0 || static_cast<size_t>(num_channels) > fft_size) {
        throw std::invalid_argument(
            "sensing_energy: num_channels must be in [1, fft_size]");
    }
    if (samp_rate <= 0) {
        throw std::invalid_argument("sensing_energy: samp_rate must be positive");
    }

    /* Calculation of Flat-top window */
    for (size_t i = 0; i < d_fft_size; i++) {
        const double n = static_cast<double>(i) / (d_fft_size - 1);
        d_flat_top_win[i] = 0.215578950 - 0.416631580 * std::cos(2 * M_PI * n) +
                            0.2772631580 * std::cos(4 * M_PI * n) -
                            0.0835789470 * std::cos(6 * M_PI * n) +
                            0.0069473680 * std::cos(8 * M_PI * n);
    }

    set_output_multiple(d_fft_size);
    message_port_register_out(d_out_port);

    if (d_nf_est) {
        d_mode = sensing_mode::NOISE_FLOOR_ESTIMATION;
    } else {
        set_nf(d_noise_floor);
        d_mode = sensing_mode::SPECTRUM_SENSING;
    }
}

/*
 * Our virtual destructor.
 */
sensing_energy_impl::~sensing_energy_impl() {}

int sensing_energy_impl::work(int noutput_items,
                              gr_vector_const_void_star& input_items,
                              gr_vector_void_star& output_items)
{
    /* Create pointer to the input data */
    const gr_complex* in = static_cast<const gr_complex*>(input_items[0]);

    d_fft_queue = noutput_items / d_fft_size;
    d_fft_cnt = 0;

    switch (d_mode) {
    case sensing_mode::NOISE_FLOOR_ESTIMATION:
        while (d_fft_cnt < d_fft_queue) {
            if (d_cycles_nf_left > 0) {
                refresh_nf(in);
                d_cycles_nf_left--;
                d_fft_cnt++;
            } else {
                d_mode = sensing_mode::SPECTRUM_SENSING;
                add_to_nf(d_threshold);
                break;
            }
        }
        break;

    case sensing_mode::SPECTRUM_SENSING:
        while (d_fft_cnt < d_fft_queue) {
            sense_and_decide(in);
            message_print(d_channel_stats.data(), d_num_channels);
            d_fft_cnt++;
        }
        break;
    }
    return noutput_items;
}

void sensing_energy_impl::sense_and_decide(const gr_complex* in)
{
    calculate_psd(in + d_fft_cnt * d_fft_size);
    volk_32f_x2_subtract_32f(
        d_psd.data(), d_noise_floor_vec_db.data(), d_psd.data(), d_fft_size);

    /* Mark the bins above the noise floor */
    for (size_t i = 0; i < d_fft_size; i++) {
        d_psd[i] = d_psd[i] < 0;
    }

    for (size_t i = 0; i < d_num_channels; i++) {
        volk_32f_accumulator_s32f(
            &d_channel_stats[i], d_psd.data() + i * d_subs_per_channel, d_subs_per_channel);
        d_channel_stats[i] = d_channel_stats[i] > d_occup_percent * d_subs_per_channel;
    }
}

void sensing_energy_impl::refresh_nf(const gr_complex* in)
{
    calculate_psd(in + d_fft_cnt * d_fft_size);

    volk_32f_x2_max_32f(
        d_noise_floor_vec_db.data(), d_psd.data(), d_noise_floor_vec_db.data(), d_fft_size);
}

void sensing_energy_impl::message_print(const float* vector, size_t vector_size)
{
    message_port_pub(d_out_port, pmt::init_f32vector(vector_size, vector));
}

void sensing_energy_impl::calculate_psd(const gr_complex* in)
{
    /* Apply flat-top window */
    volk_32fc_32f_multiply_32fc(
        d_fft.get_inbuf(), in, d_flat_top_win.data(), d_fft_size);

    /* Perform fft */
    d_fft.execute();

    /* Perform fftshift */
    const gr_complex* out = d_fft.get_outbuf();
    const size_t half = d_fft_size / 2;
    std::memcpy(d_fftshift.data(), out + half, sizeof(gr_complex) * half);
    std::memcpy(d_fftshift.data() + half, out, sizeof(gr_complex) * half);

    /* Calculate psd */
    volk_32fc_s32f_x2_power_spectral_density_32f(
        d_psd.data(), d_fftshift.data(), d_fft_size, 1, d_fft_size);
}

void sensing_energy_impl::set_nf(float val)
{
    std::fill(d_noise_floor_vec_db.begin(), d_noise_floor_vec_db.end(), val);
}

void sensing_energy_impl::add_to_nf(float val)
{
    for (auto& v : d_noise_floor_vec_db) {
        v += val;
    }
}

} /* namespace spy */
} /* namespace gr */
