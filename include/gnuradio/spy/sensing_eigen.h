/* -*- c++ -*- */
/*
 * Copyright 2017 gr-spy authors.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_SPY_SENSING_EIGEN_H
#define INCLUDED_SPY_SENSING_EIGEN_H

#include <gnuradio/spy/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace spy {

/*!
 * \brief Eigenvalue-based spectrum sensing (work in progress, does not
 * detect anything yet).
 * \ingroup spy
 */
class SPY_API sensing_eigen : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<sensing_eigen> sptr;

    /*!
     * \brief Return a shared_ptr to a new instance of spy::sensing_eigen.
     *
     * \param fft_size Number of samples processed per sensing cycle.
     * \param samp_rate Sampling rate in samples/s.
     * \param nf_est Estimate the noise floor from the input.
     * \param noise_floor Manual noise floor in dB.
     */
    static sptr make(size_t fft_size, double samp_rate, bool nf_est, float noise_floor);
};

} // namespace spy
} // namespace gr

#endif /* INCLUDED_SPY_SENSING_EIGEN_H */
