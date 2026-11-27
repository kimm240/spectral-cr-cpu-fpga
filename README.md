# Spectral continuum removal on a CPU–FPGA system

Research source code accompanying a study of spectral continuum removal (CR) for hyperspectral imagery on a Zynq-7020 CPU–FPGA system. The design uses four parallel CR lanes and a two-core Cortex-A9 software path.

## Contents

- `experiments/continuum_removal/rtl/`: selected SystemVerilog/Verilog for the upper-hull, normalization, streaming and board interface.
- `experiments/continuum_removal/matched_first/`: CPU-only and CPU–FPGA benchmark entry points.
- `experiments/continuum_removal/`: supporting CPU code, the original FPGA software build script and Vivado block-design Tcl.
- `results/first_frame_results.json`: first-processing-time measurements and their scope, including checksums.

## Reproduction status

This is an initial curated source release. A clean end-to-end reproduction from this repository has not yet been demonstrated. Original scripts may contain machine-specific tool paths and assume external inputs, startup files, board definitions, and an existing build directory. The exact EnMAP source scenes, derived tile coordinates, masks, and reference fixtures are not included here; obtain the original example data from <https://www.enmap.org/data_tools/exampledata/> and check their terms before redistribution. No sensor-to-output timing or power results are claimed.

The recorded evaluation used Vivado 2024.2, an Arty Z7-20 board, and ten selected 64 × 64 tiles with 55 bands. Processing times begin after tile and wavelength data have been staged in DDR; the JSON describes the measurement boundary. Results in milliseconds are estimates based on a separate PMU calibration. The RTL uses vendor IP in the Vivado design; vendor tools and IP are not included in this repository.

## License and contributions

A source-code license has not yet been selected. The source being public does not itself grant an open-source license. Please contact the author regarding reuse.
