#!/usr/bin/env bash
# Build the Rack Compressor plugin (Release) and start its standalone app.
exec "$(dirname "${BASH_SOURCE[0]}")/_build_and_run.sh" compressor RackCompressor "Rack Compressor"
