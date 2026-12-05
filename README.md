# gr-ofdm_alamouti
Alamouti STC using OFDM modulation
-Transmitter is ready
-Receiver pending

## Requirements
- GNU Radio 3.10 (with gr-fft)
- CMake >= 3.16, pybind11

## Build and install
```
mkdir build && cd build
cmake ..
make
ctest
sudo make install
sudo ldconfig
```

In Python the block is imported as `from gnuradio import ofdm_alamouti`.
An example flowgraph is in `examples/tx.grc`.
