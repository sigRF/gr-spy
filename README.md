# gr-spy
Testing algorithms for spectrum sensing and detection

GNU Radio out-of-tree module for GNU Radio 3.10.

## What it does

gr-spy watches a block of spectrum and reports which parts of it are in use.
It takes a stream of complex baseband samples, divides the sampled bandwidth
into a number of equal-width channels, and periodically publishes a decision
for each channel: **occupied** or **free**. This is the basic building block
of cognitive radio and dynamic spectrum access: knowing where the spectrum is
idle before transmitting, or detecting when another user appears.

### Energy sense (`spy.sensing_energy`)

An energy detector working in the frequency domain. For every `fft_size`
input samples it:

1. Applies a **flat-top window** (for accurate amplitude estimates per bin).
2. Computes the FFT, shifts it so DC is in the centre, and converts it to a
   **power spectral density** in dB.
3. Compares each frequency bin with the **noise floor**. A bin counts as
   active when its power is above the noise floor.
4. Splits the bins into `num_channels` equal channels. A channel is declared
   **occupied** when more than `occup_percent` % of its bins are active.
5. Publishes the result on the `out` message port as a float vector of length
   `num_channels`: `1.0` for occupied, `0.0` for free, ordered from the lowest
   to the highest frequency.

The noise floor can be set in two ways:

* **Manual** (`nf_est = False`): a single value in dB (`noise_floor`) is used
  for every bin.
* **Auto-tune** (`nf_est = True`): for the first 100 ms of input the block only
  listens and records, per frequency bin, the highest power it sees. It then
  adds `threshold` dB to that estimate and switches to sensing. No decisions
  are published during the estimation period, so the band should be idle
  while the block starts up.

Note: `threshold` is only applied in auto-tune mode. With a manual noise
floor, set `noise_floor` to the detection level you want directly.

| Parameter       | Meaning                                                           |
|-----------------|-------------------------------------------------------------------|
| `fft_size`      | FFT length; must be even. One decision is published per FFT.      |
| `samp_rate`     | Sampling rate in samples/s (used for the 100 ms estimation time). |
| `nf_est`        | `True` to estimate the noise floor, `False` to use `noise_floor`. |
| `noise_floor`   | Manual noise floor in dB.                                         |
| `num_channels`  | Number of equal-width channels (1 to `fft_size`).                 |
| `threshold`     | Margin in dB added to the estimated noise floor.                  |
| `occup_percent` | Percentage (1-100) of a channel's bins that must be active.       |

### Eigenvalue sense (`spy.sensing_eigen`)

Placeholder for an eigenvalue-based detector, which can detect signals below
the noise floor by exploiting correlation in the received samples. The block
structure exists but no detection is implemented yet: it consumes its input
and publishes nothing.

## Build

Requires GNU Radio >= 3.10 (runtime, fft, pybind11 bindings) and VOLK.

```sh
mkdir build && cd build
cmake ..
make -j$(nproc)
ctest
sudo make install
sudo ldconfig
```

## Usage

In Python:

```python
from gnuradio import blocks, gr, spy

tb = gr.top_block()
src = ...  # any complex sample source, e.g. an SDR source
sense = spy.sensing_energy(fft_size=1024, samp_rate=1e6, nf_est=True,
                           noise_floor=-100.0, num_channels=8,
                           threshold=10.0, occup_percent=20)
dbg = blocks.message_debug()
tb.connect(src, sense)
tb.msg_connect(sense, "out", dbg, "print")
tb.run()
```

In GNU Radio Companion the blocks appear under **[Spy]**.
`examples/sense_trans.grc` is a complete flowgraph: it generates a PSK
transmission plus noise that you can switch on and off and move in frequency,
and prints the per-channel decisions alongside a spectrum plot.
