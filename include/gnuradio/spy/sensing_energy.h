/* -*- c++ -*- */
/*
 * Copyright 2017 gr-spy authors.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_SPY_SENSING_ENERGY_H
#define INCLUDED_SPY_SENSING_ENERGY_H

#include <gnuradio/spy/api.h>
#include <gnuradio/sync_block.h>
#include <cstdint>

namespace gr {
namespace spy {

/*!
 * \brief Energy-detection spectrum sensing.
 * \ingroup spy
 *
 * \details
 * Computes a flat-top windowed PSD of every \p fft_size input samples,
 * splits the band into \p num_channels equal channels and publishes a
 * float vector on the "out" message port with 1 for each channel in which
 * more than \p occup_percent % of the bins exceed the noise floor plus
 * \p threshold dB, and 0 otherwise.
 *
 * The noise floor is either given manually (\p noise_floor, in dB) or, when
 * \p nf_est is true, estimated as the per-bin maximum PSD over the first
 * 100 ms of input.
 */
class SPY_API sensing_energy : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<sensing_energy> sptr;

    /*!
     * \brief Return a shared_ptr to a new instance of spy::sensing_energy.
     *
     * \param fft_size FFT length (even).
     * \param samp_rate Sampling rate in samples/s.
     * \param nf_est Estimate the noise floor from the input instead of using
     *        \p noise_floor.
     * \param noise_floor Manual noise floor in dB.
     * \param num_channels Number of equal-width channels in the band.
     * \param threshold Detection threshold above the noise floor, in dB.
     * \param occup_percent Percentage (1-100) of a channel's bins that must
     *        be above threshold for it to count as occupied.
     */
    static sptr make(size_t fft_size,
                     double samp_rate,
                     bool nf_est,
                     float noise_floor,
                     int num_channels,
                     float threshold,
                     uint8_t occup_percent);
};

} // namespace spy
} // namespace gr

#endif /* INCLUDED_SPY_SENSING_ENERGY_H */
